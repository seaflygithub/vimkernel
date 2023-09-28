/**
 * @file demo_tags2path.c
 * @author seafly (seafly0616@qq.com)
 * @brief 当时该程序负责把tags拷贝到各个含有源文件的子目录,从而辅助omnicppcomplete识别结构体成员
 * 		现在不需要了,是因为set tags=xxx位置出问题导致omnicppcompelte无法识别结构体成员
 * @version 0.1
 * @date 2023-09-28
 * 
 * @copyright Copyright (c) 2023
 * 
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>

#define MAX_FULL_PATH 512
#define MAX_CMD_LEN   512

int shell_execute(const char *prefix, const char *middle, const char *suffix)
{
	char cmd[MAX_CMD_LEN];
	snprintf(cmd, sizeof(cmd), "%s %s %s", prefix, middle, suffix);
	return system(cmd);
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

// dir1/dir2/file.c --> dir1/dir2
void text_del_file(uint8_t *fullpath)
{
	char *end = &fullpath[strlen(fullpath) - 1];

	while ( (*end) != '/' )
	{
		end--;
	}

	while ( (*end) != '\0' )
	{
		*end = 0;
		end++;
	}
}

int main(int argc, const char *argv[])
{
	if (argc != 3)
	{
		fprintf(stderr,"usage: %s  <op>  <projdir>\n", argv[0]);
		fprintf(stderr,"  e.g: %s  0  dir1   --copy tags into dirs\n", argv[0]);
		fprintf(stderr,"  e.g: %s  1  dir1   --delete tags from dirs\n", argv[0]);
		return -1;
	}
	int op = atoi(argv[1]);
	const char *projdir = argv[2];

	char cmd[MAX_CMD_LEN] = {0};
	memset(cmd, 0, sizeof(cmd));

	snprintf(cmd, sizeof(cmd), 
			"find %s -name \"*.c\" -o -name \"*.cpp\"", projdir);

	char fullpath[MAX_FULL_PATH];
	char olldpath[MAX_FULL_PATH] = "";
	char *ptr = NULL;

	int count = 0;
	FILE *fp = popen(cmd, "r");

	if (op == 0) //copy tags into dirs
	{
		if (fp) {
			memset(cmd, 0, sizeof(cmd));
			snprintf(cmd, sizeof(cmd), "cp -rvf %s/tags ", projdir);

			while ( !feof(fp) )
			{
				memset(fullpath, 0, sizeof(fullpath));
				ptr = fgets(fullpath, sizeof(fullpath), fp);
				if (ptr)
				{
					text_del_linebreaks(fullpath, sizeof(fullpath));
					//printf("full path: %s\n", ptr);

					text_del_file(fullpath);
					//printf("pure path: %s\n", ptr);

					if ( memcmp(fullpath, olldpath, sizeof(fullpath)) )
					{
						memset(olldpath, 0, sizeof(olldpath));
						strcpy(olldpath, fullpath);
						//printf("copy tags into path: %s\n", fullpath);

						if ( strcmp(fullpath, projdir) )
							shell_execute(cmd, fullpath, ""); 
					}
				}
			}

			fclose(fp);
		}
	}

	if (op) //delete tags from dirs
	{
		if (fp) {

			while ( !feof(fp) )
			{
				memset(fullpath, 0, sizeof(fullpath));
				ptr = fgets(fullpath, sizeof(fullpath), fp);
				if (ptr)
				{
					text_del_linebreaks(fullpath, sizeof(fullpath));
					//printf("full path: %s\n", ptr);

					text_del_file(fullpath);
					//printf("pure path: %s\n", ptr);

					if ( memcmp(fullpath, olldpath, sizeof(fullpath)) )
					{
						memset(olldpath, 0, sizeof(olldpath));
						strcpy(olldpath, fullpath);
						//printf("copy tags into path: %s\n", fullpath);

						// such as: rm -rf dir1/dir2/tags
						memset(cmd, 0, sizeof(cmd));
						snprintf(cmd, sizeof(cmd), "rm -rf %s/tags", fullpath);

						//printf("%s\n", cmd);
						shell_execute(cmd, "", ""); 
					}
				}
			}

			fclose(fp);
		}
	}

	return 0;
}

