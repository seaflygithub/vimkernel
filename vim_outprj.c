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

// 说明: 以工具软件为粒度的任务细分例程
// 编译: gcc vim_outprj.c -o vim_outprj.run -lcjson -lpthread && sudo cp -rvf vim_outprj.run /usr/bin/ ; sudo cp -rvf vim_prjcfg.json /usr/bin/
// 运行: cp -rvf /usr/bin/vim_prjcfg.json ./ ; vim_outprj.run -d -f vim_prjcfg.json ; vim_outprj.run -c -f vim_prjcfg.json
// #define DEMO_SOFTTOOL_GRANULARITY

// 说明: 以文件类型为粒度的任务细分例程
// 编译: gcc vim_outprj.c -o vim_outprj.run -lpthread && sudo cp -rvf vim_outprj.run /usr/bin/
// 运行: vim_outprj.run
// #define DEMO_INPUT_TYPE_GRANULARITY

// 说明: 以文件数量为粒度的任务细分例程
// 编译: gcc vim_outprj.c -o vim_outprj.run -lpthread && sudo cp -rvf vim_outprj.run /usr/bin/
// 运行: vim_outprj.run
#define DEMO_FILE_COUNT_GRANULARITY




#define MAX_CMD_LEN  1024
static long str2num(const char *str);
static void text_del_linebreaks(uint8_t *buf, int buflen);
static const char *path_get_posfname(const char *abspath);
static int cmdline_del_multispaces(char *newcmd, const char *oldcmd, int cmdlen);
int cmdline_wildcard_replace(char *newcmd, int newlen, 
        const char *oldcmd, const char *keyword, const char *keyval);

static void wildcard_str_replace(char *ptr, const char *keyword);
static int fread_text(const char *jsonfile, char *buf, long buflen);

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
    const char *end = &abspath[abslen - 1];
    while ( *end != '/' ) end--;
    return (end+1);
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


#ifdef DEMO_SOFTTOOL_GRANULARITY

#include "cjson/cJSON.h"
static char jsonContent[0x100000] = {0};
static sem_t g_wait_ctags;
static sem_t g_wait_cscope;
static sem_t g_wait_cscope_files;
static sem_t g_wait_filenames_echo;
static sem_t g_wait_filenames_find;

static void program_usage(const char *program);
static int json_combine_element(char *combine, int cblen, cJSON *objarray);

void program_usage(const char *program)
{
    fprintf(stderr, "usage: %s  -c  -f <vim_prjcfg.json>   --create project files\n", program);
    fprintf(stderr, "       %s  -d  -f <vim_prjcfg.json>   --delete project files\n", program);
}

int json_combine_element(char *combine, int cblen, cJSON *objarray)
{
    int elem_cnt = cJSON_GetArraySize(objarray);
    char *elem_val = NULL;
    memset(combine, 0, sizeof(combine));
    for (uint32_t elem_idx = 0; elem_idx < elem_cnt; elem_idx++)
    {
        elem_val = cJSON_GetStringValue(cJSON_GetArrayItem(objarray, elem_idx));
        strcat(combine, elem_val);
        strcat(combine, " ");
    }
    return 0;
}

void *thread_exe_shell(void *arg)
{
    pthread_detach(pthread_self());

    char cmd[MAX_CMD_LEN];
    strcpy(cmd, (const char *)arg);

    if ( strstr(cmd, "ctags") && strstr(cmd, "kinds") ) 
    {
        printf("executing   => %s\n", cmd);
        system(cmd);
        printf("executed(ok)=> %s\n", cmd);
        sem_post(&g_wait_ctags);
    }
    else if ( (strstr(cmd, "find")) && (strstr(cmd, "cscope")) )
    {
        printf("executing   => %s\n", cmd);
        system(cmd);
        printf("executed(ok)=> %s\n", cmd);
        sem_post(&g_wait_cscope_files);
    }
    else if ( strstr(cmd, "cscope") && strstr(cmd, "Rbq") )
    {
        sem_wait(&g_wait_cscope_files);
        printf("executing   => %s\n", cmd);
        system(cmd);
        printf("executed(ok)=> %s\n", cmd);
        sem_post(&g_wait_cscope);
    }
	else if ( strstr(cmd, "filenametags") && strstr(cmd, "echo") )
	{
        printf("executing   => %s\n", cmd);
        system(cmd);
        printf("executed(ok)=> %s\n", cmd);
        sem_post(&g_wait_filenames_echo);
	}
	else if ( strstr(cmd, "filenametags") && strstr(cmd, "find") )
	{
		sem_wait(&g_wait_filenames_echo);
        printf("executing   => %s\n", cmd);
        system(cmd);
        printf("executed(ok)=> %s\n", cmd);
        sem_post(&g_wait_filenames_find);
	}

    pthread_exit(NULL);
}

int main(int argc, char const *argv[])
{

    int ret = 0;
    char jsonfile[512] = {0};
    int opt_create = 0;//0=delete, 1=create

    cJSON *objRoot = NULL;

    int option;
    // such as ./program.run  -d  -f test.json
    while ((option = getopt(argc, (char * const*)argv, "cdf:h")) != -1)
    {
        switch (option)
        {
        case 'c':
            opt_create = 1;
            printf("Get create vim project objects\n");
            break;
        case 'd':
            opt_create = 0;
            printf("Get delete vim project objects\n");
            break;
        case 'f':
            memset(jsonfile, 0, sizeof(jsonfile));
            strcpy(jsonfile, optarg);
            printf("Get vim project configure file is %s\n", jsonfile);
            break;
        case 'h':
            program_usage(argv[0]);
            goto main_exit;
            break;
        default:
            break;
        }
    }


    if (!opt_create)  //delete project objs
    {
        if ( strnlen(jsonfile, sizeof(jsonfile)) <= 0 ) {
            program_usage("nojsonfile");
            goto main_exit;
        }

        memset(jsonContent, 0, sizeof(jsonContent));
        ret = fread_text(jsonfile, jsonContent, sizeof(jsonContent));
        if (ret < 0) {
            goto main_exit;
        }

        objRoot = cJSON_Parse((const char *)jsonContent);
        if (0 == objRoot) {
            fprintf(stderr, "cJSON_Parse() failed, %s\r\n", cJSON_GetErrorPtr());
            goto main_exit;
        }

        cJSON *objOutputs = cJSON_GetObjectItem(objRoot, "output_project_files");
        if (!objOutputs) {
            fprintf(stderr, "cJSON_GetObjectItem(proto_rules) failed, %s\n", cJSON_GetErrorPtr());
            goto main_exit;
        }

        const char *outputs = cJSON_GetStringValue(objOutputs);
        if (outputs && (strnlen(outputs, 1024) > 0))
        {
            char cmd[MAX_CMD_LEN];
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd,MAX_CMD_LEN,"rm -rf %s", outputs);
            printf("call: %s\n", cmd);
            system(cmd);
            printf("call: %s complete\n", cmd);
            goto main_exit;
        }
    }

    if (opt_create) // create vim project
    {
        if ( strnlen(jsonfile, sizeof(jsonfile)) <= 0 ) {
            program_usage("nojsonfile");
            goto main_exit;
        }

		struct timeval timestart, timeend;
		
		gettimeofday(&timestart, NULL);

		pthread_t tid;
        sem_init(&g_wait_ctags, 0, 0);
        sem_init(&g_wait_cscope, 0, 0);
        sem_init(&g_wait_cscope_files, 0, 0);
        sem_init(&g_wait_filenames_echo, 0, 0);
        sem_init(&g_wait_filenames_find, 0, 0);

        memset(jsonContent, 0, sizeof(jsonContent));
        ret = fread_text(jsonfile, jsonContent, sizeof(jsonContent));
        if (ret < 0) {
            goto main_exit;
        }

        objRoot = cJSON_Parse((const char *)jsonContent);
        if (0 == objRoot) {
            fprintf(stderr, "cJSON_Parse() failed, %s\r\n", cJSON_GetErrorPtr());
            goto main_exit;
        }

        cJSON *objCmds = cJSON_GetObjectItem(objRoot, "shell_commands");
        int cmd_cnt = cJSON_GetArraySize(objCmds);
        char *cmdstr = NULL;
        for (uint32_t cmd_idx = 0; cmd_idx < cmd_cnt; cmd_idx++)
        {
            cmdstr = cJSON_GetStringValue(cJSON_GetArrayItem(objCmds, cmd_idx));
            // printf("cmdstr[seq:%d] = %s\n", cmd_idx, cmdstr);

            char cmd_combine1[MAX_CMD_LEN];
            char cmd_combine2[MAX_CMD_LEN];

            memset(cmd_combine1, 0, sizeof(cmd_combine1));
            strcpy(cmd_combine1, cmdstr);

            if ( strstr(cmd_combine1, "input_directories") )
            {
                char combine[MAX_CMD_LEN];

                // 把数组成员拼接成一整条字符串
                cJSON *objElements = cJSON_GetObjectItem(objRoot, "input_directories");
                ret = json_combine_element(combine, sizeof(combine), objElements);
                // printf("input_directories(combine) = %s\n", combine);

                // 插值替换
                ret = cmdline_wildcard_replace(cmd_combine1, sizeof(cmd_combine1),
                            cmd_combine1, "input_directories", combine);
            }
            // printf("cmd_combine1[seq:%d] = %s\n", cmd_idx, cmd_combine1);

            memset(cmd_combine2, 0, sizeof(cmd_combine2));
            strcpy(cmd_combine2, cmd_combine1);
            if ( strstr(cmd_combine2, "input_find_types") )
            {
                char combine[MAX_CMD_LEN];
                
                // 把数组成员拼接成一整条字符串
                cJSON *objElements = cJSON_GetObjectItem(objRoot, "input_find_types");
                ret = json_combine_element(combine, sizeof(combine), objElements);
                // printf("input_find_types(combine) = %s\n", combine);

                // 插值替换
                ret = cmdline_wildcard_replace(cmd_combine2, sizeof(cmd_combine2),
                            cmd_combine2, "input_find_types", combine);
            }

            // !!! final command will execute by follow code !!!
            cmdline_del_multispaces(cmd_combine2, cmd_combine2, sizeof(cmd_combine2));

            // if is ctags, execute it through thread
            if ( ( strstr(cmd_combine2, "ctags") && strstr(cmd_combine2, "kinds") ) || 
                 ( strstr(cmd_combine2, "cscope") && strstr(cmd_combine2, "Rbq") ) ||
                 ( strstr(cmd_combine2, "filenametags") && strstr(cmd_combine2, "echo") ) ||
                 ( strstr(cmd_combine2, "filenametags") && strstr(cmd_combine2, "find") ) ||
                 ( (strstr(cmd_combine2, "find")) && (strstr(cmd_combine2, "cscope")) ) )
            {
                ret = pthread_create(&tid, NULL, thread_exe_shell, (void *)cmd_combine2);
				usleep(1000 * 100);
            }


            // patch for filenametags
            if ( strstr(cmd_combine2, "filenametags") && strstr(cmd_combine2, "find") )
            {
				//ret = pthread_create(&tid, NULL, thread_patch_filenametags, (void *)cmd_combine2);
				//usleep(1000 * 100);
				
				sem_wait(&g_wait_filenames_find);

				int ret = 0;
				FILE *fp_r = fopen("filenametags", "r");
				FILE *fp_w = fopen("filenametags.tmp", "w+");
				char txtline[512];
				const char *fname = NULL;

				// write first line
				memset(txtline, 0, sizeof(txtline));
				fgets(txtline, sizeof(txtline), fp_r);
				fprintf(fp_w, "%s", txtline);
				fflush(fp_w);

				while ( !feof(fp_r) )
				{
					memset(txtline, 0, sizeof(txtline));
					fgets(txtline, sizeof(txtline), fp_r);
					text_del_linebreaks(txtline, sizeof(txtline));
					fname = path_get_posfname(txtline);

					fprintf(fp_w, "%s\t%s\t1\n", fname, txtline);
					fflush(fp_w);
				}

				fclose(fp_r);
				fclose(fp_w);
				ret = system("mv -v filenametags.tmp filenametags");

            }

        }

        sem_wait(&g_wait_ctags);
		printf("ctags work complete!\n");
        sem_wait(&g_wait_cscope);
		printf("cscope work complete!\n");
		
		gettimeofday(&timeend, NULL);
		long elapsed_us = 
			(timeend.tv_sec - timestart.tv_sec) * 1000000 + 
			(timeend.tv_usec - timestart.tv_usec);
		long elapsed_ms = elapsed_us / 1000;
		double elapsed_sec = (double)elapsed_ms / 1000;
		printf("Total elapsed time is %lf sec\n", elapsed_sec);

    }

main_exit:
    cJSON_Delete(objRoot);
    return ret;
}

#endif // DEMO_SOFTTOOL_GRANULARITY


#ifdef DEMO_INPUT_TYPE_GRANULARITY

static sem_t g_wait_tmp_filenametags_c;
static sem_t g_wait_tmp_filenametags_h;
static sem_t g_wait_tmp_filenametags_s;
static sem_t g_wait_tmp_filenametags_lds;
static sem_t g_wait_tmp_cscope_c;
static sem_t g_wait_tmp_cscope_h;
static sem_t g_wait_tmp_cscope_s;
static sem_t g_wait_tmp_cscope_lds;
static sem_t g_wait_tmp_ctags_c;
static sem_t g_wait_tmp_ctags_h;
static sem_t g_wait_tmp_ctags_s;
static sem_t g_wait_tmp_ctags_lds;

void *thread_filenametags_c(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "echo '!_TAG_FILE_SORTED  2  /2=foldcase' > filenametags_c ; find . -name '*.c' | sort -f >> filenametags_c";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_filenametags_c);

	pthread_exit(NULL);
}

void *thread_filenametags_h(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "echo '!_TAG_FILE_SORTED  2  /2=foldcase' > filenametags_h ; find . -name '*.h' -type f | sort -f >> filenametags_h";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_filenametags_h);

	pthread_exit(NULL);
}

void *thread_filenametags_s(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "echo '!_TAG_FILE_SORTED  2  /2=foldcase' > filenametags_s ; find . -name '*.S' -type f | sort -f >> filenametags_s";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_filenametags_s);

	pthread_exit(NULL);
}

void *thread_filenametags_lds(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "echo '!_TAG_FILE_SORTED  2  /2=foldcase' > filenametags_lds ; find . -name '*.lds' -type f | sort -f >> filenametags_lds";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_filenametags_lds);

	pthread_exit(NULL);
}

void *thread_cscope_c(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "find . -name '*.c' | sort > cscope.files_c ; cscope -Rb -i cscope.files_c -f cscope.out_c 2>/dev/null";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_cscope_c);

	pthread_exit(NULL);
}

void *thread_cscope_h(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "find . -name '*.h' | sort > cscope.files_h ; cscope -Rb -i cscope.files_h -f cscope.out_h 2>/dev/null";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_cscope_h);

	pthread_exit(NULL);
}

void *thread_cscope_s(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "find . -name '*.S' | sort > cscope.files_S ; cscope -Rb -i cscope.files_S -f cscope.out_s 2>/dev/null";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_cscope_s);

	pthread_exit(NULL);
}

void *thread_cscope_lds(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "find . -name '*.lds' | sort > cscope.files_lds ; cscope -Rb -i cscope.files_lds -f cscope.out_lds 2>/dev/null";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_cscope_lds);

	pthread_exit(NULL);
}

void *thread_ctags_c(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "ctags -R --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p -f tags_c `find . -name '*.c'`";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_ctags_c);

	pthread_exit(NULL);
}

void *thread_ctags_h(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "ctags -R --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p -f tags_h `find . -name '*.h'`";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_ctags_h);

	pthread_exit(NULL);
}

void *thread_ctags_s(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "ctags -R --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p -f tags_s `find . -name '*.S'`";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_ctags_s);

	pthread_exit(NULL);
}

void *thread_ctags_lds(void *arg)
{
	pthread_detach(pthread_self());

	char cmd[MAX_CMD_LEN] = "ctags -R --c++-kinds=+px --fields=+iaS --extras=+fq --excmd=p -f tags_lds `find . -name '*.lds'`";

	printf("running     ==> %s\n", cmd);
	system(cmd);
	printf("running(OK) ==> %s\n", cmd);
	sem_post(&g_wait_tmp_ctags_lds);

	pthread_exit(NULL);
}

// cp -rvf /usr/bin/vim_prjcfg.json ./ ; vim_outprj.run
int main(void)
{
	int ret = 0;
	pthread_t tid;
	struct timeval timestart, timeend;

	system("rm -rf filenametags* 2>/dev/null");
	system("rm -rf cscope* 2>/dev/null");
	system("rm -rf tags* 2>/dev/null");

	sem_init(&g_wait_tmp_filenametags_c,0,0);
	sem_init(&g_wait_tmp_filenametags_h,0,0);
	sem_init(&g_wait_tmp_filenametags_s,0,0);
	sem_init(&g_wait_tmp_filenametags_lds,0,0);

	sem_init(&g_wait_tmp_cscope_c,0,0);
	sem_init(&g_wait_tmp_cscope_h,0,0);
	sem_init(&g_wait_tmp_cscope_s,0,0);
	sem_init(&g_wait_tmp_cscope_lds,0,0);

	sem_init(&g_wait_tmp_ctags_c,0,0);
	sem_init(&g_wait_tmp_ctags_h,0,0);
	sem_init(&g_wait_tmp_ctags_s,0,0);
	sem_init(&g_wait_tmp_ctags_lds,0,0);

	gettimeofday(&timestart, NULL);

	ret = pthread_create(&tid, NULL, thread_filenametags_c, NULL);
	ret = pthread_create(&tid, NULL, thread_filenametags_h, NULL);
	ret = pthread_create(&tid, NULL, thread_filenametags_s, NULL);
	ret = pthread_create(&tid, NULL, thread_filenametags_lds, NULL);

	ret = pthread_create(&tid, NULL, thread_cscope_c, NULL);
	ret = pthread_create(&tid, NULL, thread_cscope_h, NULL);
	ret = pthread_create(&tid, NULL, thread_cscope_s, NULL);
	ret = pthread_create(&tid, NULL, thread_cscope_lds, NULL);

	ret = pthread_create(&tid, NULL, thread_ctags_c, NULL);
	ret = pthread_create(&tid, NULL, thread_ctags_h, NULL);
	ret = pthread_create(&tid, NULL, thread_ctags_s, NULL);
	ret = pthread_create(&tid, NULL, thread_ctags_lds, NULL);

	sem_wait(&g_wait_tmp_filenametags_c);
	sem_wait(&g_wait_tmp_filenametags_h);
	sem_wait(&g_wait_tmp_filenametags_s);
	sem_wait(&g_wait_tmp_filenametags_lds);

	sem_wait(&g_wait_tmp_cscope_c);
	sem_wait(&g_wait_tmp_cscope_h);
	sem_wait(&g_wait_tmp_cscope_s);
	sem_wait(&g_wait_tmp_cscope_lds);

	sem_wait(&g_wait_tmp_ctags_c);
	sem_wait(&g_wait_tmp_ctags_h);
	sem_wait(&g_wait_tmp_ctags_s);
	sem_wait(&g_wait_tmp_ctags_lds);

	gettimeofday(&timeend, NULL);
	long elapsed_us = 
		(timeend.tv_sec - timestart.tv_sec) * 1000000 + 
		(timeend.tv_usec - timestart.tv_usec);
	long elapsed_ms = elapsed_us / 1000;
	double elapsed_sec = (double)elapsed_ms / 1000;
	printf("Total elapsed time is %lf sec\n", elapsed_sec);
	return 0;
}

#endif // DEMO_INPUT_TYPE_GRANULARITY



#ifdef DEMO_FILE_COUNT_GRANULARITY

// input_total_flist.txt
static long g_input_total_count = 0;
static int  g_input_group_count = 16;

int flist_split_groups(int grp_cnt)
{
    // 命令: rm -rf test_sub_* ; split -d -l 3 test_list.txt test_sub_
    // 说明: 拆分 test_list.txt 文件, 拆分后的每个最多3行, -d表示以index为文件尾缀

    // 命令: rm -rf test_sub_* ; split -d -n l/3 test_list.txt test_sub_
    // 说明: 把总文件拆分成3个子文件并按照行来拆分(-n l/3),并以index作为尾缀(-d)

    char cmd[MAX_CMD_LEN];
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "rm -rf input_flist_sub* ; split -d -n l/%d input_flist_total.txt input_flist_sub_", grp_cnt);
    return system(cmd);
}

ssize_t flist_generate(void)
{
    ssize_t ret = 0;
    ret = system("find . -name '*.c' -o -name '*.h' -o -name '*.S' -o -name '*.lds' > input_flist_total.txt");

    char strcnt[32];
    FILE *fp = popen("find . -name '*.c' -o -name '*.h' -o -name '*.S' -o -name '*.lds' | wc -l", "r");
    if (fp) {
        fgets(strcnt, sizeof(strcnt), fp);
        text_del_linebreaks(strcnt, sizeof(strcnt));
        ret = str2num(strcnt);
    }
    return ret;
}

int main(int argc, char const *argv[])
{
    int ret = 0;
    g_input_total_count = flist_generate();
    printf("flist_generate() count is %ld\n", g_input_total_count);

    ret = flist_split_groups(g_input_group_count);
    return 0;
}

#endif // DEMO_FILE_COUNT_GRANULARITY

