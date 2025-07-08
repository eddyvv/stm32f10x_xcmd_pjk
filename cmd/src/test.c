/*
 * @Author: your name
 * @Date: 2021-09-22 22:33:17
 * @LastEditTime: 2021-10-11 13:41:50
 * @LastEditors: Please set LastEditors
 * @Description: In User Settings Edit
 * @FilePath: /xcmd/extensions/test/test.c
 */
#include <string.h>
#include <stdlib.h>
#include "xcmd.h"
#include "test.h"

#define EXIT_MESSAGE() xcmd_print(g_cmder, "press \"q\" or \"Q\" to exit!\r\n")

#define EXIT_CHECK()                 \
    do                               \
        (toupper(GET_CHAR()) == 'Q') \
        {                            \
            uint8_t c;               \
            if (GET_CHAR(&c))        \
            {                        \
                switch (c)           \
                case 'q':            \
                case 'Q':            \
                case 0x1B:           \
                    return;          \
            }                        \
        }                            \
    while (0);

static uint8_t param_check(int need, int argc, char*argv[])
{
    uint8_t i,ret = 0;
    if(need<(argc))
    {
        ret = 1;
    }
    else
    {
        xcmd_print("err need %d but input %d:\r\n", need, argc-1);
    	xcmd_print("input= ");
	    for(i=0; i<argc; i++)
	    {
	        if(argv[i] != NULL)
	        {
	            xcmd_print("%s ", argv[i]);
	        }
	    }
	    xcmd_print("\r\n");
        ret = 0;
    }
    return ret;
}

static int cmd_example(int argc, char* argv[])
{
    uint8_t i;
    if(param_check(1, argc, argv))
	{
		if(strcmp(argv[1], "-s") == 0)
		{
			for(i=2; i<argc; i++)
		    {
		    	xcmd_print("%s\r\n", argv[i]);
			}
		}
		if(strcmp(argv[1], "-i") == 0)
		{
			for(i=2; i<argc; i++)
		    {
		    	xcmd_print("%d\r\n", atoi(argv[i]));
			}
		}
		if(strcmp(argv[1], "-f") == 0)
		{
			for(i=2; i<argc; i++)
		    {
		    	xcmd_print("%f\r\n", atof(argv[i]));
			}
		}
	}
    return 0;
}

static int cmd_history(int argc, char* argv[])
{
    uint16_t len = xcmd_history_len();

    do
    {
        xcmd_history_next();
    }while(len--);

    while(1)
    {
        char *line = xcmd_history_prev();
        if(line)
        {
            xcmd_print("%s\r\n", line);
        }
        else
        {
            break;
        }
    }
    return 0;
}

static int cmd_delete_cmd(int argc, char* argv[])
{
    int res = 0;
    if (argc == 2)
    {
        res = xcmd_unregister_cmd(argv[1]);
        if (res)
        {
            goto error;
        }
    }
    return 0;
error:
    xcmd_print("Too many parameters are entered or there is no command\r\n");
    return -1;
}

static int cmd_delete_key(int argc, char* argv[])
{
    int res = 0;
    if (argc == 2)
    {
        res = xcmd_unregister_key(argv[1]);
        if (res)
        {
            goto error;
        }
    }
    return 0;
error:
    xcmd_print("Too many parameters are entered or there is no command\r\n");
    return -1;
}

/*********************************/

int g_debug_level=1;
float g_threshold=1.0f;
char g_device_name[32] = "DefaultDevice";

typedef struct {
    const char *name;
    void *ptr;
    enum {
        VAR_TYPE_INT,
        VAR_TYPE_FLOAT,
        VAR_TYPE_STRING,
        VAR_TYPE_BOOL
    } type;
    size_t size; // 字符串类型表示缓冲区大小
		const char *description;  // 描述字段
} global_var_t;

// 全局变量表
static global_var_t global_vars[] = {
    {"g_debug_level", &g_debug_level, VAR_TYPE_INT, 0},
    {"g_threshold", &g_threshold, VAR_TYPE_FLOAT, 0},
    {"g_device_name", g_device_name, VAR_TYPE_STRING, sizeof(g_device_name)},
};

static int setvar_cmd(int argc, char **argv)
{
    if (argc != 3) {
        printf("Usage: setvar <variable_name> <value>\r\n");
        return -1;
    }

    char *var_name = argv[1];
    char *value_str = argv[2];
    
    
    for (size_t i = 0; i < sizeof(global_vars)/sizeof(global_vars[0]); i++) {
        if (strcmp(global_vars[i].name, var_name) == 0) {
            // ????,???????
            switch (global_vars[i].type) {
                case VAR_TYPE_INT:
                    *(int *)global_vars[i].ptr = atoi(value_str);
                    printf("Set %s = %d\r\n", var_name, *(int *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_FLOAT:
                    *(float *)global_vars[i].ptr = atof(value_str);
                    printf("Set %s = %.2f\r\n", var_name, *(float *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_STRING:
                    strncpy((char *)global_vars[i].ptr, value_str, global_vars[i].size-1);
                    ((char *)global_vars[i].ptr)[global_vars[i].size-1] = '\0';
                    printf("Set %s = %s\r\n", var_name, (char *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_BOOL:
                    if (strcmp(value_str, "true") == 0 || strcmp(value_str, "1") == 0) {
                        *(bool *)global_vars[i].ptr = true;
                    } else {
                        *(bool *)global_vars[i].ptr = false;
                    }
                    printf("Set %s = %s\r\n", var_name, *(bool *)global_vars[i].ptr ? "true" : "false");
                    break;
                default:
                    printf("Error: Unsupported variable type\r\n");
                    return -1;
            }
            return 0;
        }
    }
    
    printf("Error: Variable '%s' not found\r\n", var_name);
    return -1;
}

static int showvar_cmd(int argc, char **argv)
{
    if (argc == 1) {
        // 显示所有变量及其值
        printf("Listing all global variables:\r\n");
        printf("--------------------------------\r\n");
        
        for (size_t i = 0; i < sizeof(global_vars)/sizeof(global_vars[0]); i++) {
            printf("%-20s = ", global_vars[i].name);
            
            // 根据类型显示值
            switch (global_vars[i].type) {
                case VAR_TYPE_INT:
                    printf("%d", *(int *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_FLOAT:
                    printf("%.4f", *(float *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_STRING:
                    printf("\"%s\"", (char *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_BOOL:
                    printf("%s", *(bool *)global_vars[i].ptr ? "true" : "false");
                    break;
                default:
                    printf("<unknown type>");
                    break;
            }
            
            // 如果有描述，显示描述信息
            if (global_vars[i].description != NULL) {
                printf("  // %s", global_vars[i].description);
            }
            
            printf("\r\n");
        }
        
        printf("--------------------------------\r\n");
        printf("Total: %d variables\r\n", (int)(sizeof(global_vars)/sizeof(global_vars[0])));
        return 0;
    }
    
    if (argc != 2) {
        printf("Usage: showvar [variable_name]\r\n");
        printf("       (no argument to list all variables)\r\n");
        return -1;
    }

    char *var_name = argv[1];
    
    // ????????*,????????
    if (strcmp(var_name, "*") == 0) {
        return showvar_cmd(1, NULL); // ?????????
    }
    
    // ?????????????
    for (size_t i = 0; i < sizeof(global_vars)/sizeof(global_vars[0]); i++) {
        if (strcmp(global_vars[i].name, var_name) == 0) {
            printf("%-20s = ", global_vars[i].name);
            
            switch (global_vars[i].type) {
                case VAR_TYPE_INT:
                    printf("%d", *(int *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_FLOAT:
                    printf("%.4f", *(float *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_STRING:
                    printf("\"%s\"", (char *)global_vars[i].ptr);
                    break;
                case VAR_TYPE_BOOL:
                    printf("%s", *(bool *)global_vars[i].ptr ? "true" : "false");
                    break;
                default:
                    printf("<unknown type>");
                    break;
            }
            
            if (global_vars[i].description != NULL) {
                printf("  // %s", global_vars[i].description);
            }
            
            printf("\r\n");
            return 0;
        }
    }
    
    printf("Error: Variable '%s' not found\r\n", var_name);
    return -1;
}

/*********************************/


static int cmd_ctr_q(void* pv)
{
    xcmd_print("this is ctr+q");
    return 0;
}

static int cmd_ctr_c(void* pv)
{
    xcmd_print("^C\r\n");
    return 0;
}

static int cmd_ctr_l(void* pv)
{
    xcmd_exec("clear");
    return 0;
}

static int cmd_print_color(int argc, char* argv[])
{
    xcmd_print(TX_DEF      "txt_color = DEF    \r\n"   TX_DEF);
    xcmd_print(TX_RED      "txt_color = RED    \r\n"   TX_DEF);
    xcmd_print(TX_BLACK    "txt_color = BLACK  \r\n"   TX_DEF);
    xcmd_print(TX_GREEN    "txt_color = GREEN  \r\n"   TX_DEF);
    xcmd_print(TX_YELLOW   "txt_color = YELLOW \r\n"   TX_DEF);
    xcmd_print(TX_BLUE     "txt_color = BLUE   \r\n"   TX_DEF);
    xcmd_print(TX_WHITE    "txt_color = WHITE  \r\n"   TX_DEF);
    xcmd_print(TX_WHITE    "txt_color = WHITE  \r\n"   TX_DEF);

    xcmd_print(BK_DEF       "background_color = BK_DEF"    BK_DEF "\r\n");
    xcmd_print(BK_BLACK     "background_color = BK_BLACK"  BK_DEF "\r\n");
    xcmd_print(BK_RED       "background_color = BK_RED"    BK_DEF "\r\n");
    xcmd_print(BK_GREEN     "background_color = BK_GREEN"  BK_DEF "\r\n");
    xcmd_print(BK_YELLOW    "background_color = BK_YELLOW" BK_DEF "\r\n");
    xcmd_print(BK_BLUE      "background_color = BK_BLUE"   BK_DEF "\r\n");
    xcmd_print(BK_WHITE     "background_color = BK_WHITE"  BK_DEF "\r\n");
    return 0;
}

XCMD_EXPORT_CMD(history, cmd_history, "show history list")
XCMD_EXPORT_CMD(example, cmd_example, "example [-f|-i|-s] [val]")
XCMD_EXPORT_CMD(color,   cmd_print_color, "printf color text")

static xcmd_t cmds[] = 
{
#ifndef ENABLE_XCMD_EXPORT
    {"history", cmd_history,     "show history list",        NULL},
    {"example", cmd_example,     "example [-f|-i|-s] [val]", NULL},
    {"delcmd",  cmd_delete_cmd,  "delete cmd [val]",         NULL},
    {"delkey",  cmd_delete_key,  "delete key [val]",         NULL},
    {"color",   cmd_print_color, "printf color text",        NULL},
		{"setvar",  setvar_cmd,      "Setting variable values eg: setvar a 5",  NULL},
		{"showvar", showvar_cmd,      "show var",        NULL},
#endif
};

static xcmd_key_t keys[] = 
{
#ifndef ENABLE_XCMD_EXPORT
    {KEY_CTR_Q, cmd_ctr_q, "ctr+q", NULL},
		{KEY_CTR_C, cmd_ctr_c, "ctr+c", NULL},
		{KEY_CTR_L, cmd_ctr_l, "ctr+l", NULL},
#endif
};

void test_cmd_init(void)
{
    xcmd_cmd_register(cmds, sizeof(cmds)/sizeof(xcmd_t));
}

void test_keys_init(void)
{
    xcmd_key_register(keys, sizeof(keys)/sizeof(xcmd_key_t));
}
