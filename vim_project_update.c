#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <unistd.h>
#include <ctype.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/sem.h>
#include <sys/time.h>
#include <sys/stat.h>

// 说明: 在文件数量分组基础上,参数化一些输入,以及输出命令序列
// 编译: gcc vim_outprj.c -o vim_outprj.run -lpthread && sudo cp -rvf vim_outprj.run /usr/bin/
// 运行: vim_outprj.run -c  --clean all objects
// 运行: vim_outprj.run -d "dir1 dir2" -g 8 -t "*.c *.h *.S *.lds"
#define DEMO_FILE_COUNT_IOARG

// Archived by seafly (seafly0616@qq.com)
// reference website:
//		https://blog.csdn.net/MoDa_Li/article/details/82156888
//		https://www.cnblogs.com/lewki/p/14343894.html
#define FMT_RESET_ALL "\e[0m" //重置所有属性
#define FMT_SET_BOLD "\e[1m" //粗体/明亮(Bold/Bright)
#define FMT_SET_DIM "\e[2m" //暗淡(Dim)
#define FMT_SET_UNDERLINED "\e[4m" //下划线(Underlined)
#define FMT_SET_BLINK "\e[5m" //闪烁(Blink)
#define FMT_SET_INVERTED "\e[7m" //反转（反转前景色和背景色）
#define FMT_SET_HIDDEN "\e[8m" //隐藏（对密码有用）

// foreground color
#define FMT_FGC_DEFAULT "\e[39m" //默认前景色
#define FMT_FGC_BLACK "\e[30m" //黑色
#define FMT_FGC_RED "\e[31m" //红色
#define FMT_FGC_GREEN "\e[32m" //绿色
#define FMT_FGC_YELLOW "\e[33m" //黄色
#define FMT_FGC_BLUE "\e[34m" //蓝色
#define FMT_FGC_MAGENTA "\e[35m" //品红(粉红)
#define FMT_FGC_CYAN "\e[36m" //青色(靛蓝)
#define FMT_FGC_L_GRAY "\e[37m" //浅灰色(light gray)
#define FMT_FGC_D_GRAY "\e[90m" //深灰色(dark gray)
#define FMT_FGC_L_RED "\e[91m" //Light red
#define FMT_FGC_L_GREEN "\e[92m" //Light green
#define FMT_FGC_L_YELLOW "\e[93m" //Light yellow
#define FMT_FGC_L_BLUE "\e[94m" //Light blue
#define FMT_FGC_L_MAGENTA "\e[95m" //Light magenta
#define FMT_FGC_L_CYAN "\e[96m" //Light cyan
#define FMT_FGC_WHITE "\e[97m" //White

// background color
#define FMT_BGC_DEFAULT "\e[49m" //默认前景色
#define FMT_BGC_BLACK "\e[40m" //黑色
#define FMT_BGC_RED "\e[41m" //红色
#define FMT_BGC_GREEN "\e[42m" //绿色
#define FMT_BGC_YELLOW "\e[43m" //黄色
#define FMT_BGC_BLUE "\e[44m" //蓝色
#define FMT_BGC_MAGENTA "\e[45m" //品红(粉红)
#define FMT_BGC_CYAN "\e[46m" //青色(靛蓝)
#define FMT_BGC_L_GRAY "\e[47m" //浅灰色(light gray)
#define FMT_BGC_D_GRAY "\e[100m" //深灰色(dark gray)
#define FMT_BGC_L_RED "\e[101m" //Light red
#define FMT_BGC_L_GREEN "\e[102m" //Light green
#define FMT_BGC_L_YELLOW "\e[103m" //Light yellow
#define FMT_BGC_L_BLUE "\e[104m" //Light blue
#define FMT_BGC_L_MAGENTA "\e[105m" //Light magenta
#define FMT_BGC_L_CYAN "\e[106m" //Light cyan
#define FMT_BGC_WHITE "\e[107m" //White


#define MAX_CMD_LEN  2048
static long str2num(const char *str);
static int shell_execute(const char *prefix, const char *middle, const char *suffix);
static void text_del_linebreaks(uint8_t *buf, int buflen);
static const char *path_get_posfname(const char *abspath);
static int cmdline_del_multispaces(char *newcmd, const char *oldcmd, int cmdlen);
int cmdline_wildcard_replace(char *newcmd, int newlen, 
        const char *oldcmd, const char *keyword, const char *keyval);

static void wildcard_str_replace(char *ptr, const char *keyword);
static int fread_text(const char *jsonfile, char *buf, long buflen);

// 用来拼接含有两个文件名称的命令的
// 比如: cmd_wildcard_2file(cmd, 1, 6, "cat input_filelist_sub_", " | sort -f >> output_filenametags_sub_", "");
// 结果: cat input_filelist_sub_06 | sort -f >> output_filenametags_sub_06
#define cmd_wildcard_2file(cmd, grp_digit, grp_idx, prefix, middle, suffix)  \
	do { \
		switch(grp_digit) \
		{ \
			case 1: \
			case 2: \
				snprintf(cmd, sizeof(cmd), prefix "%02d" middle "%02d" suffix, grp_idx, grp_idx);\
				break; \
			case 3: \
				snprintf(cmd, sizeof(cmd), prefix "%03d" middle "%03d" suffix, grp_idx, grp_idx);\
				break; \
			case 4: \
				snprintf(cmd, sizeof(cmd), prefix "%04d" middle "%04d" suffix, grp_idx, grp_idx);\
				break; \
			case 5: \
				snprintf(cmd, sizeof(cmd), prefix "%05d" middle "%05d" suffix, grp_idx, grp_idx);\
				break; \
			case 6: \
				snprintf(cmd, sizeof(cmd), prefix "%06d" middle "%06d" suffix, grp_idx, grp_idx);\
				break; \
			default: \
				fprintf(stderr, \
						"%s():%d:Error: count of cpu cores must less than 1 million\n",\
						__func__,__LINE__);\
				break;\
		} \
	}while(0)

#define filename_wildcard(fname, len, grp_digit, grp_idx, prefix, middle, suffix)  \
	do { \
		switch(grp_digit) \
		{ \
			case 1: \
			case 2: \
				snprintf(fname, len, prefix "%02d" middle suffix, grp_idx);\
				break; \
			case 3: \
				snprintf(fname, len, prefix "%03d" middle suffix, grp_idx);\
				break; \
			case 4: \
				snprintf(fname, len, prefix "%04d" middle suffix, grp_idx);\
				break; \
			case 5: \
				snprintf(fname, len, prefix "%05d" middle suffix, grp_idx);\
				break; \
			case 6: \
				snprintf(fname, len, prefix "%06d" middle suffix, grp_idx);\
				break; \
			default: \
				fprintf(stderr, \
						"%s():%d:Error: count of cpu cores must less than 1 million\n",\
						__func__,__LINE__);\
				break;\
		} \
	}while(0)

int shell_execute(const char *prefix, const char *middle, const char *suffix)
{
	char cmd[MAX_CMD_LEN];
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "%s %s %s", prefix, middle, suffix);
	return system(cmd);
}

long str2num(const char *str)
{
    char *endptr;
    return strtol(str, &endptr, 0);
}

void text_del_linebreaks(uint8_t *buf, int buflen)
{
    for (uint32_t i = 0; i < buflen; i++)
    {
        if ( (buf[i] == '\r') || (buf[i] == '\n') ) {
            buf[i] = '\0';
            i -= 2;
            continue;
        }
    }
}

const char *path_get_posfname(const char *abspath)
{
    int abslen = strlen(abspath);

	if ( !strstr(abspath, "/") )
	{
		return NULL;
	}

    const char *end = &abspath[abslen - 1];
	while (1) {
		if ( end == abspath ) return end;
		if ( *end == '/' ) break;
		end--;
	}
    return (end+1); // such "./abc.txt" returns "abc.txt"
}

int cmdline_del_multispaces(char *newcmd, const char *oldcmd, int cmdlen)
{
    char tmpcmd[MAX_CMD_LEN];
    memset(tmpcmd, 0, cmdlen);

    strcpy(tmpcmd, oldcmd);
    memset(newcmd, 0, cmdlen);

    for (int i = 0, j=0; (tmpcmd[j] != '\0') && (j < cmdlen); )
    {
        newcmd[i] = tmpcmd[j];

        if ( isspace(tmpcmd[j]) && isspace(tmpcmd[j+1]) )
        {
            j+=1;
            continue;
        }
        
        i+=1;
        j+=1;
    }
}

// 把命令行中的关键字替换成通配符所对应的变量值
int cmdline_wildcard_replace(char *newcmd, int newlen, 
        const char *oldcmd, const char *keyword, const char *keyval)
{
    char tmpcmd[MAX_CMD_LEN];
    char *ptr;
    // memset(newcmd, 0, sizeof(newcmd));
    strcpy(newcmd, oldcmd);
    ptr = newcmd;

    while ( (*ptr) != '\0' ) {
        ptr = strstr(ptr, keyword);
        if (ptr) {
            wildcard_str_replace(ptr, keyword);
            
            memset(tmpcmd, 0, sizeof(tmpcmd));
            snprintf(tmpcmd, sizeof(tmpcmd), newcmd, keyval);

            memset(newcmd, 0, sizeof(newlen));
            memcpy(newcmd, tmpcmd, sizeof(tmpcmd));
            ptr = newcmd;
            continue;
        } else {
            break;
        }
    }
    return 0;
}

// ptr = "keyword ..." --> ptr = " %s     ..."
void wildcard_str_replace(char *ptr, const char *keyword)
{
    int klen = strlen(keyword);

    for (int i = 0; i < klen; i++)
        ptr[i] = ' ';

    ptr[0] = ' ';
    ptr[1] = '%';
    ptr[2] = 's';
}

int fread_text(const char *jsonfile, char *buf, long buflen)
{
    FILE *fp = fopen(jsonfile, "r");
    if (!fp) {
        fprintf(stderr, "%s(): open %s failed, %s\n", __func__, jsonfile, strerror(errno));
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    ssize_t fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (fsize > buflen) {
        fprintf(stderr, "%s(): invalid buflen, fsize(%ld) > buflen(%ld)\n", __func__, fsize, buflen);
        fclose(fp);
        return -1;
    }

    if (fread(buf, 1, fsize, fp) < 0) {
        fprintf(stderr, "%s(): read %s failed, %s\n", __func__, jsonfile, strerror(errno));
        fclose(fp);
        return -1;
    }

    fflush(fp);
    fclose(fp);
    return 0;
}

#ifdef DEMO_FILE_COUNT_IOARG 
#define PREFIX_SUB_CSCOPE "output_cscope_"
#define PREFIX_SUB_CTAGS  "output_ctags_"
#define PREFIX_SUB_FNTAGS "output_filenametag_"
#define VIMSCRIPT_RELOAD_FILENAME  "vim_project_reload.vim"
#define VIMCMD_PRELOAD_FILENAME  "vim_project_preload.vim"

static int g_input_group_count = 0;
static int g_group_count_digit = 0;
static sem_t  *g_wait_filenametags = NULL;
static sem_t  *g_wait_ctags = NULL;
static sem_t  *g_wait_cscope = NULL;

static void print_usage(const char *program);
static int update_vimscript(void);
static void output_files_clean(void);
static int input_flist_generate(const char *dirs, const char *types);
static int get_number_digits(long num);
static int input_flist_split_groups(int grp_cnt);
static int build_cmd_find(char *cmd, int cmdlen, const char *dirs, const char *types);

static void *thread_ctags(void *arg);
static void *thread_cscope(void *arg);
static void *thread_filenametags(void *arg);


void print_usage(const char *program)
{
	fprintf(stderr, "usage: %s  [option] ...\n", program);
	fprintf(stderr, "usage: %s  [option] ...\n", program);
	fprintf(stderr, "usage: %s  [option] ...\n", program);

	fprintf(stderr, "\n");
	fprintf(stderr, "    e.g: %s -c        --clean objects of project\n", program);
	fprintf(stderr, "    e.g: %s -d \".\" -t \"*.c *.h\" -g 4    --generate project in vim_project dir\n", program);
	fprintf(stderr, "    e.g: %s -d \". /usr/include /usr/local/include\" -t \"*.c *.h\" -g 4\n", program);
	fprintf(stderr, "\n");

	fprintf(stderr, "    -c                     --clean objects of project\n");
	fprintf(stderr, "    -d \"dir1 dir2 dir3\"    --project ref dirs (default is .)\n");
	fprintf(stderr, "    -t \"*.c *.h ...\"       --project ref types\n");
	fprintf(stderr, "    -g 4                   --such as 4 groups for project objects generate\n");
	fprintf(stderr, "    -h                     --show this help\n");

	fprintf(stderr, "\nexample:\n");
	fprintf(stderr, FMT_FGC_L_GREEN "    " FMT_FGC_L_YELLOW "%s" FMT_FGC_L_GREEN " -d \".\" -t \"*.c *.h\" -g 1\n", program);
	fprintf(stderr, FMT_FGC_L_GREEN "    vim -s vim_project/vim_project_preload.vim \n" FMT_RESET_ALL);
	fprintf(stderr, "or\n");
	fprintf(stderr, FMT_FGC_L_GREEN "    " FMT_FGC_L_YELLOW "%s" FMT_FGC_L_GREEN " -d \".\" -t \"*.c *.h\" -g 1\n" FMT_RESET_ALL, program);
	fprintf(stderr, FMT_FGC_L_GREEN "    vim -s vim_project/vim_project_preload.vim -S vim_project/vim_session\n" FMT_RESET_ALL);
	fprintf(stderr, "\n");
}

int init_environment(void)
{
	int ret = 0;
	output_files_clean();

	struct stat stbuf;
	ret = stat("vim_project", &stbuf);
	if (ret < 0) {
		system("mkdir -p  vim_project");
	}

    g_wait_filenametags = malloc(sizeof(sem_t) * g_input_group_count);
    g_wait_ctags        = malloc(sizeof(sem_t) * g_input_group_count);
    g_wait_cscope       = malloc(sizeof(sem_t) * g_input_group_count);

	if ( (!g_wait_filenametags) || (!g_wait_ctags) || (!g_wait_cscope) )
	{
		fprintf(stderr,"%s():%d:Error:malloc() failed, %s\n", __func__,__LINE__,strerror(errno));
		return -1;
	}

    for (int i = 0; i < g_input_group_count; i++)
    {
        ret = sem_init(&g_wait_filenametags[i], 0, 0);
        ret = sem_init(&g_wait_ctags[i], 0, 0);
        ret = sem_init(&g_wait_cscope[i], 0, 0);
    }
	return ret;
}

void release_environment(void)
{
    for (int i = 0; i < g_input_group_count; i++)
    {
		sem_destroy(&g_wait_filenametags[i]);
        sem_destroy(&g_wait_ctags[i]);
        sem_destroy(&g_wait_cscope[i]);
    }

    free(g_wait_filenametags);
    free(g_wait_ctags);
    free(g_wait_cscope);
}

int update_vimscript(void)
{
	int ret = 0;
	/*
	   
	   // 为了使其在vim打开后生效,存放在默认的插件目录:
	   // vimscript: ${HOME}/.vim/plugin/vim_project_reload.vim

	   // 在打开vim的情况下,normal模式下输入如下命令即可重新载入工程文件
	   // :VimProjectReload<CR>

	   // 文件内容样式如下:
		command! VimProjectReload call VimProject_Reload()
		function! VimProject_Reload()
			cscope reset
			cscope add aaaa
			cscope add bbb
			cscope add cccc
			set tags=
			set tags+=xxx
			set tags+=yyy
			set tags+=zzz
			let g:LookupFile_TagExpr = '"output_filenametags"'
			echo "vim project reload complete"
			return 0
		endfunction

	 */

	/*

	   // 在打开vim时通过参数方式传入vim,以便一步载入所有离散的工程文件
	   // 在指定该文件作为参数后,vim打开后会自动执行该文件里的相关命令
	   // vimcmd: vim_project/vim_project_preload.vim

	   // 文件内容样式如下:
		:cscope reset
		:cscope add aaaa
		:cscope add bbb
		:cscope add cccc
		:set tags=
		:set tags+=xxx
		:set tags+=yyy
		:set tags+=zzz
		:let g:LookupFile_TagExpr = '"output_filenametags"'
		:echo "vim project reload complete"

	 */
	
	char sub_name[64];
	char vimscript_reload_file[64];
	char vimcmd_preload_file[64];
	
	memset(vimscript_reload_file, 0, sizeof(vimscript_reload_file));
	memset(vimcmd_preload_file, 0, sizeof(vimcmd_preload_file));
	snprintf(vimscript_reload_file, sizeof(vimscript_reload_file), "vim_project/%s", VIMSCRIPT_RELOAD_FILENAME);
	snprintf(vimcmd_preload_file, sizeof(vimcmd_preload_file), "vim_project/%s", VIMCMD_PRELOAD_FILENAME);
	
	FILE *fp_reload = fopen(vimscript_reload_file, "w+");
	FILE *fp_preload = fopen(vimcmd_preload_file, "w+");
	if (fp_reload && fp_preload) {

		fputs("command! VimProjectReload call VimProject_Reload()\n", fp_reload);
		fputs("function! VimProject_Reload()\n", fp_reload);

		fprintf(fp_reload, "\tcscope reset\n");
		fprintf(fp_preload, ":cscope reset\n");
		for (int grp_idx = 0; grp_idx < g_input_group_count; grp_idx++)
		{
			memset(sub_name, 0, sizeof(sub_name));
			filename_wildcard(sub_name, sizeof(sub_name), 
					g_group_count_digit, grp_idx, "vim_project/output_cscope_", "", "");

			fprintf(fp_reload, "\tcscope add %s\n", sub_name);
			fprintf(fp_preload, ":cscope add %s\n", sub_name);
		}

		// patch for SrcExpl
		fprintf(fp_reload, "\tset tags=\n");
		fprintf(fp_preload, ":set tags=\n");
		for (int grp_idx = 0; grp_idx < g_input_group_count; grp_idx++)
		{
			memset(sub_name, 0, sizeof(sub_name));
			filename_wildcard(sub_name, sizeof(sub_name), 
					g_group_count_digit, grp_idx, "output_ctags_", "", "");
			fprintf(fp_reload, "\tset tags+=%s\n", sub_name);
			fprintf(fp_preload, ":set tags+=%s\n", sub_name);
		}

		fprintf(fp_reload, "\tlet g:LookupFile_TagExpr='\"vim_project/output_filenametags\"'\n");
		fprintf(fp_reload, "\techo \"[vimkernel] vim project tags/cscope database reload complete !!!\"\n");

		fprintf(fp_preload, ":let g:LookupFile_TagExpr='\"vim_project/output_filenametags\"'\n");
		fprintf(fp_preload, ":echo \"[vimkernel] vim project tags/cscope database preload complete !!!\"\n");

		fprintf(fp_reload, "\treturn 0\n");
		fprintf(fp_reload, "endfunction\n");

		fclose(fp_reload);
		fclose(fp_preload);

		// 该脚本需要在不退出vim的情况下实现工程文件的reload功能，
		// 因此需要把其移动到打开vim默认就能自动识别的地方。
		const char *home_dir = getenv("HOME");
		if (home_dir) {

			char cmd[MAX_CMD_LEN] = "";
			char plugin_dir[64] = "";
			snprintf(plugin_dir, sizeof(plugin_dir), "%s/.vim/plugin", home_dir);

			snprintf(cmd, sizeof(cmd), "mkdir -p %s 2>/dev/null", plugin_dir);
			system(cmd);

			memset(cmd, 0, sizeof(cmd));
			snprintf(cmd, sizeof(cmd), "mv -v vim_project/vim_project_reload.vim %s", plugin_dir);
			system(cmd);

		}
	} else {
		fprintf(stderr,"Error:Unable create %s, %s\n", VIMSCRIPT_RELOAD_FILENAME, strerror(errno));
		return -1;
	}

	// combine into one output_filenametags
	char cmd[MAX_CMD_LEN] = "echo '!_TAG_FILE_SORTED  2  /2=foldcase' > vim_project/output_filenametags";
	ret = system(cmd);
	for (int grp_idx = 0; grp_idx < g_input_group_count; grp_idx++)
	{
		memset(sub_name, 0, sizeof(sub_name));
		memset(cmd, 0, sizeof(cmd));
		filename_wildcard(sub_name, sizeof(sub_name), g_group_count_digit, grp_idx, "vim_project/output_filenametag_", "", "");
		snprintf(cmd,sizeof(cmd),"cat %s >> vim_project/output_filenametags", sub_name);
		ret = system(cmd);
	}
	system("rm -rf vim_project/output_filenametag_*");

	// patch for SrcExpl
	system("mv -v vim_project/output_ctags_* ./");

	return ret;
}

int input_flist_split_groups(int grp_cnt)
{
    // 命令: rm -rf test_sub_* ; split -d -l 3 test_list.txt test_sub_
    // 说明: 拆分 test_list.txt 文件, 拆分后的每个最多3行, -d表示以index为文件尾缀

    // 命令: rm -rf test_sub_* ; split -d -n l/3 test_list.txt test_sub_
    // 说明: 把总文件拆分成3个子文件并按照行来拆分(-n l/3),并以index作为尾缀(-d)

    char cmd[MAX_CMD_LEN];
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), 
			"split -d -n l/%d vim_project/input_filelist_total.txt vim_project/input_filelist_sub_", grp_cnt);
    return system(cmd);
}

int get_number_digits(long num)
{
	long number = num;
	int count = 1;
	while (1)
	{
		number = number/10;
		if ( number == 0 )
		{
			break;
		}
		count++;
	}
	return count;
}

int input_flist_generate(const char *dirs, const char *types)
{
	// find dir1 dir2 -name "*.c" -o -name "*.h" > input_filelist_total.txt
	char cmd[MAX_CMD_LEN];
	build_cmd_find(cmd, sizeof(cmd), dirs, types);
    return shell_execute(cmd, " > vim_project/input_filelist_total.txt", "");
}

void *thread_ctags(void *arg)
{
    pthread_detach(pthread_self());
    int grp_idx = *((int *)arg);

    printf("running    ==> %s[%d] ...\n", __func__, grp_idx);
    char cmd[MAX_CMD_LEN];
    memset(cmd, 0, sizeof(cmd));

    // "ctags -R --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p -f output_ctags_01 -L input_filelist_sub_01";
	cmd_wildcard_2file(cmd, g_group_count_digit, grp_idx, 
			"ctags --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p -f vim_project/output_ctags_", 
			" -L vim_project/input_filelist_sub_", "");

    system((const char *)cmd);

    printf("running(OK)==> %s[%d] complete!\n", __func__, grp_idx);
    sem_post(&g_wait_ctags[grp_idx]);
    pthread_exit(NULL);
}

void *thread_cscope(void *arg)
{
    pthread_detach(pthread_self());
    int grp_idx = *((int *)arg);

    printf("running    ==> %s[%d] ...\n", __func__, grp_idx);
    char cmd[MAX_CMD_LEN];
    memset(cmd, 0, sizeof(cmd));

    // "cscope -Rb -i input_filelist_sub_01 -f output_cscope_01 2>/dev/null";
	cmd_wildcard_2file(cmd, g_group_count_digit, grp_idx, 
			"cscope -Rb -i vim_project/input_filelist_sub_", " -f vim_project/output_cscope_", " 2>/dev/null");

    snprintf(cmd, sizeof(cmd), 
        "cscope -Rb -i vim_project/input_filelist_sub_%02d -f vim_project/output_cscope_%02d 2>/dev/null", grp_idx, grp_idx);
    system(cmd);

    printf("running(OK)==> %s[%d] complete!\n", __func__, grp_idx);
    sem_post(&g_wait_cscope[grp_idx]);
    pthread_exit(NULL);
}

int format_filenametags(int digit, int grp_idx)
{
	char fname_cur[64]; // output_filenametag_01
	char fname_tmp[64]; // output_filenametag_01.vim_cmd
	char cmd[MAX_CMD_LEN];

	memset(fname_cur, 0, sizeof(fname_cur));
	memset(fname_tmp, 0, sizeof(fname_tmp));
	filename_wildcard(fname_cur, sizeof(fname_cur), digit, grp_idx, "vim_project/output_filenametag_", "", "");
	filename_wildcard(fname_tmp, sizeof(fname_tmp), digit, grp_idx, "vim_project/output_filenametag_", "", ".tmp");

	//printf("--------------------> fname_cur = %s\n", fname_cur);
	//printf("--------------------> fname_tmp = %s\n", fname_tmp);

	int ret = 0;
	int lines = 0;
	FILE *fp_r = fopen(fname_cur, "r");
	FILE *fp_w = fopen(fname_tmp, "w+");
	char txtline[512];
	const char *fname = NULL;

	while ( !feof(fp_r) )
	{
		lines++;
		memset(txtline, 0, sizeof(txtline));
		fgets(txtline, sizeof(txtline), fp_r);
		text_del_linebreaks(txtline, sizeof(txtline));
		fname = path_get_posfname(txtline);

		//if (!fname) printf("--------------------> %s: %d: abspath = %s\n", fname_cur, lines, txtline);
		fname? fprintf(fp_w, "%s\t%s\t1\n", fname, txtline):0;
		fflush(fp_w);
	}

	fclose(fp_r);
	fclose(fp_w);
	memset(cmd, 0, sizeof(cmd));
	snprintf(cmd, sizeof(cmd), "mv -v %s %s", fname_tmp, fname_cur);
	return system(cmd);
}

void *thread_filenametags(void *arg)
{
    pthread_detach(pthread_self());
    int grp_idx = *((int *)arg);

    printf("running    ==> %s[%d] ...\n", __func__, grp_idx);
    char cmd[MAX_CMD_LEN];
    memset(cmd, 0, sizeof(cmd));
	
	// "cat input_filelist_sub_06 | sort -f >> output_filenametag_06";
	cmd_wildcard_2file(cmd, g_group_count_digit, grp_idx, 
			"cat vim_project/input_filelist_sub_", " | sort -f >> vim_project/output_filenametag_", "");

    system(cmd);
	format_filenametags(g_group_count_digit, grp_idx);

    printf("running(OK)==> %s[%d] complete!\n", __func__, grp_idx);
    sem_post(&g_wait_filenametags[grp_idx]);
    pthread_exit(NULL);
}

void output_files_clean(void)
{
	system("rm -rf	vim_project/input_*");
	system("rm -rf	vim_project/output_*");

	// patch for SrcExpl
	system("rm -rf	output_ctags_*");
}

int strlen_espace(const char *types)
{
	int length = 0;
	const char *ptr = types;
	while (1)
	{
		if ( isspace(*ptr) || (*ptr == 0) ) break;
		length++;
		ptr++;
	}
	return length;
}

int build_cmd_find(char *cmd, int cmdlen, const char *dirs, const char *types)
{
	char find_types[MAX_CMD_LEN];
	const char *ptr = NULL;
	const char *name1 = "-name \"";
	const char *name2 = " -o -name \"";
	const char *starp = "*.";

	// find . -name "*.c" -o -mame "*.h" -o -name "*.s"
	//        -name "*.c" -o -mame "*.h" -o -name "*.s"

	ptr = types;
	memset(find_types, 0, sizeof(find_types));
	int offset = 0;

	ptr = strstr(ptr, starp);
	if (!ptr) goto cmd_find_end;

	// -name *.c
	strcpy(&find_types[offset], name1);
	offset += strlen(name1);
	memcpy(&find_types[offset], ptr, strlen_espace(ptr));
	offset += strlen_espace(ptr);
	find_types[offset] = '\"';
	offset += 1;
	ptr += 2;

	while (1) {
		ptr = strstr(ptr, starp);
		if (!ptr) break;

		strcpy(&find_types[offset], name2);
		offset += strlen(name2);

		// -o -name *.h
		memcpy(&find_types[offset], ptr, strlen_espace(ptr));
		offset += strlen_espace(ptr);

		find_types[offset] = '\"';
		offset += 1;

		ptr += 2;
	}

cmd_find_end:
	memset(cmd, 0, cmdlen);
	snprintf(cmd, cmdlen, "find %s %s", dirs, find_types);
	//printf("cmd = %s\n", cmd);
	return 0;
}

int main(int argc, char *argv[])
{
    int option;
	int opt_clean = 0;
	char opt_dirs[MAX_CMD_LEN] = ".";
	char opt_type[MAX_CMD_LEN] = "*.c *.h *.S *.lds";

	if (argc < 2) {
		print_usage(argv[0]);
		return -1;
	}

    int ret = 0;
    struct timeval timestart, timeend;

    // such as ./program.run  -d  -f test.json
    while ((option = getopt(argc, (char * const*)argv, "cd:g:t:h")) != -1)
    {
        switch (option)
        {
        case 'c':
			printf("[-c] Cleaning projects ...\n");
			opt_clean = 1;
            break;
        case 'd':
			memset(opt_dirs, 0, sizeof(opt_dirs));
			strncpy(opt_dirs, optarg, sizeof(opt_dirs));
			printf("[-d] Input opt_dirs = %s\n", opt_dirs);
            break;
        case 'g':
			g_input_group_count = str2num(optarg);
			if ( g_input_group_count <= 0 ) {
				print_usage(argv[0]);
				fprintf(stderr,FMT_SET_BLINK FMT_SET_BOLD FMT_FGC_L_RED "    ======> Error: option -g num must >= 1 <======\n\n" FMT_RESET_ALL);
				exit(1);
			}
			printf("[-g] Input opt_grps = %d\n", g_input_group_count);
            break;
        case 't':
			memset(opt_type, 0, sizeof(opt_type));
			strncpy(opt_type, optarg, sizeof(opt_type));
			printf("[-t] Input opt_type = %s\n", opt_type);
            break;
        case 'h':
			print_usage(argv[0]);
            goto main_exit;
            break;
        default:
            break;
        }
    }

	if (opt_clean) {
		output_files_clean();
		system("rm -rf	vim_project");
		goto main_exit;
	}

	output_files_clean();

	gettimeofday(&timestart, NULL);
	ret = init_environment();
	if (ret < 0) {
		fprintf(stderr,"init env failed, %s\n", strerror(errno));
		return -1;
	}

	g_group_count_digit = get_number_digits(g_input_group_count);
	ret = input_flist_generate(opt_dirs, opt_type);
	ret = input_flist_split_groups(g_input_group_count);

	pthread_t tid;
	for (int i = 0; i < g_input_group_count; i++)
	{
		ret = pthread_create(&tid, NULL, thread_ctags, (void *)&i);
		ret = pthread_create(&tid, NULL, thread_cscope, (void *)&i);
		ret = pthread_create(&tid, NULL, thread_filenametags, (void *)&i);
		if (ret < 0) {
			fprintf(stderr,"thread create failed, %s\n", strerror(errno));
			return -1;
		}
		usleep(1000 * 100);
	}

	for (int i = 0; i < g_input_group_count; i++)
	{
		sem_wait(&g_wait_filenametags[i]);
		sem_wait(&g_wait_ctags[i]);
		sem_wait(&g_wait_cscope[i]);
	}
    
	release_environment();
	ret = update_vimscript();

	/**
	 * Fix VimLeave save session error
	 *
	 * Error info such as:
	 * Error detected while processing VimLeave Auto commands for "*":
	 * E190: Cannot open "vim_project/vim_session.vim" for writing
	 */
	system("chmod 777 vim_project/vim_session.vim");

	gettimeofday(&timeend, NULL);
	long elapsed_us = 
		(timeend.tv_sec - timestart.tv_sec) * 1000000 + 
		(timeend.tv_usec - timestart.tv_usec);
	long elapsed_ms = elapsed_us / 1000;
	double elapsed_sec = (double)elapsed_ms / 1000;
	printf("Total elapsed time is %lf sec\n", elapsed_sec);
main_exit:
	return 0;
}

#endif // DEMO_FILE_COUNT_IOARG


