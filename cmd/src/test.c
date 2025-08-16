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
#include "cmsis_os.h"

#include "adc.h"
#include "tim.h"
#include "i2c.h"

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

extern osMutexId_t VarMutexHandle;
				
				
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

typedef enum {
    VAR_TYPE_INT,
    VAR_TYPE_FLOAT,
    VAR_TYPE_STRING,
    VAR_TYPE_BOOL,
    VAR_TYPE_CUSTOM // 自定义显示/设置的类型
} VarType;

typedef struct {
    const char *name;      // 变量路径名(eg "system.debug_level" 或 "device.config.name")
    void *ptr;            // 变量指针
    VarType type;        // 变量类型
    size_t size;         // 对于字符串、数组表示最大长度
    const char *desc;    // 变量描述
    int (*validator)(void *var, const char *value); // 可选验证函数
    void (*printer)(void *var); // 可选自定义打印函数
} VarEntry;

// ???????
typedef struct {
    int debug_level;
    float threshold;
    char name[32];
    bool enabled;
} DeviceConfig;

static int g_debug_level = 1;
static float g_system_temp = 25.5f;
static DeviceConfig g_device_config = {
    .debug_level = 2,
    .threshold = 1.5f,
    .name = "DefaultDevice",
    .enabled = true
};

static VarEntry var_table[] = {
    {"g_debug_level", 	    &g_debug_level,                 VAR_TYPE_INT, 		  0,      "System debug level (0-3)", NULL, NULL},
    {"g_system_temp", 	    &g_system_temp,                 VAR_TYPE_FLOAT, 	  0,      "System temperature"},
    
    {"device.debug",        &g_device_config.debug_level,   VAR_TYPE_INT,       0,      "Device debug level"},
    {"device.threshold",    &g_device_config.threshold,     VAR_TYPE_FLOAT,     0,      "Device threshold"},
    {"device.name",         g_device_config.name,           VAR_TYPE_STRING,    sizeof(g_device_config.name), "Device name"},
    {"device.enabled",      &g_device_config.enabled,       VAR_TYPE_BOOL,      0,      "Device enabled status"},
    
};

static void showvar_print_value(const VarEntry *entry)
{
    if (entry->printer)
	{
        entry->printer(entry->ptr);
        return;
    }

    switch (entry->type)
	{
        case VAR_TYPE_INT:
            printf("%d\r\n", *(int *)entry->ptr);
            break;
				
        case VAR_TYPE_FLOAT:
            printf("%.4f\r\n", *(float *)entry->ptr);
            break;
				
        case VAR_TYPE_STRING:
            printf("\"%s\"\r\n", (char *)entry->ptr);
            break;
				
        case VAR_TYPE_BOOL:
            printf("%s\r\n", *(bool *)entry->ptr ? "true" : "false");
            break;
				
        case VAR_TYPE_CUSTOM:
            printf("<custom type>\r\n");
            break;
    }
}

static int cmd_setvar(int argc, char **argv)
{
    if (argc != 3)
	{
        printf("Usage:\r\n\tsetvar <variable_path> <value>\r\n");
        printf("\tExample: setvar device.name \"NewDevice\"\r\n");
        return -1;
    }

    const char *var_path = argv[1];
    const char *value_str = argv[2];
    VarEntry *entry = NULL;
    int ret = -1;
    
    for (size_t i = 0; i < sizeof(var_table)/sizeof(var_table[0]); i++)
	{
        if (strcmp(var_table[i].name, var_path) == 0)
		{
            entry = &var_table[i];
            break;
        }
    }
    
    if (entry == NULL)
	{
        printf("Variable '%s' not found\r\n", var_path);
        return -1;
    }

//    if (osMutexAcquire(VarMutexHandle, 100) != osOK)
//		{
//        printf("Error: Could not acquire lock\r\n");
//        return -1;
//    }
    
    do
	{
        switch (entry->type)
		{
            case VAR_TYPE_INT:
			{
                int value = atoi(value_str);
                if (entry->validator && !entry->validator(&value, value_str))
				{
                    printf("Invalid value for %s\r\n", var_path);
                    break;
                }
                *(int *)entry->ptr = value;
                ret = 0;
                break;
            }
                
            case VAR_TYPE_FLOAT:
			{
                float value = atof(value_str);
                if (entry->validator && !entry->validator(&value, value_str))
				{
                    printf("Invalid value for %s\r\n", var_path);
                    break;
                }
                *(float *)entry->ptr = value;
                ret = 0;
                break;
            }
                
            case VAR_TYPE_STRING:
			{
                if (strlen(value_str) >= entry->size)
				{
                    printf("Value too long, max %zu chars\r\n", entry->size-1);
                    break;
                }
                strncpy((char *)entry->ptr, value_str, entry->size-1);
                ((char *)entry->ptr)[entry->size-1] = '\0';
                ret = 0;
                break;
            }
                
            case VAR_TYPE_BOOL:
			{
                bool value = ((strcasecmp(value_str, "true") == 0) || 
                              (strcasecmp(value_str, "on") == 0) || 
                              (atoi(value_str) != 0));
                *(bool *)entry->ptr = value;
                ret = 0;
                break;
            }
                
            case VAR_TYPE_CUSTOM:
                if (entry->validator && !entry->validator(entry->ptr, value_str))
				{
                    printf("Invalid value for %s\r\n", var_path);
                    break;
                }
                ret = 0;
                break;
        }
        
        if (ret == 0)
		{
            printf("Set %s = ", var_path);
            showvar_print_value(entry);
        }
    } while (0);
    
    //osMutexRelease(VarMutexHandle);
    return ret;
}


static int cmd_showvar(int argc, char *argv[])
{
    if (argc == 1)
	{
        // 显示所有变量
        printf("Available variables:\r\n");
        printf("===================\r\n");
        for (size_t i = 0; i < sizeof(var_table)/sizeof(var_table[0]); i++)
		{
            printf("%-20s = ", var_table[i].name);
            showvar_print_value(&var_table[i]);
        }
        return 0;
    }
    
    if (argc != 2)
	{
        printf("Usage: showvar [variable_path]\r\n");
        return -1;
    }

    const char *var_path = argv[1];
    
    // 支持通配符*
    if (strcmp(var_path, "*") == 0)
	{
        return cmd_showvar(1, NULL);
    }
    
    // 支持前缀匹配 (如 "device.*")
    if (strstr(var_path, ".*"))
	{
        char path_copy[64];
        strncpy(path_copy, var_path, sizeof(path_copy)-1);
        path_copy[sizeof(path_copy)-1] = '\0';
        
        char *prefix = strtok(path_copy, ".*");
        int found = 0;
        
        for (size_t i = 0; i < sizeof(var_table)/sizeof(var_table[0]); i++)
		{
            if (strncmp(var_table[i].name, prefix, strlen(prefix)) == 0)
			{
                printf("%-20s = ", var_table[i].name);
                showvar_print_value(&var_table[i]);
                found = 1;
            }
        }
        
        if (!found)
		{
            printf("No variables matching '%s.*'\r\n", prefix);
            return -1;
        }
        return 0;
    }
    
    // 精确查找
    for (size_t i = 0; i < sizeof(var_table)/sizeof(var_table[0]); i++)
	{
        if (strcmp(var_table[i].name, var_path) == 0)
		{
            printf("%-20s = ", var_table[i].name);
            showvar_print_value(&var_table[i]);
            return 0;
        }
    }
    
    printf("Variable '%s' not found\r\n", var_path);
    return -1;
}

static int cmd_showuid(int argc, char *argv[])
{
	uint32_t chipId[3] = {0};
	chipId[0] =*(volatile unsigned long *)(0x1ffff7e8);
	chipId[1] =*(volatile unsigned long *)(0x1ffff7ec);
	chipId[2] =*(volatile unsigned long *)(0x1ffff7f0);
	
	printf("MCU UID: %08x-%08x-%08x",chipId[0],chipId[1],chipId[2]);
	
	return 0;
}

static int cmd_getvolt(int argc, char *argv[])
{
	adc_getval();
	
	return 0;
}


static int cmd_top(int argc, char *argv[])
{
	cpu_top();
	
	return 0;
}

static int cmd_reset(int argc, char *argv[])
{ 
	printf("resetting ...\r\n");
	
	__set_FAULTMASK(1);
	NVIC_SystemReset(); 
	
	return 0;
}

static void _cmd_i2c_usage(void)
{
	char *usage = "\
	\r\nUsage:\r\n\
	i2c reset - re-init the i2c controller\r\n\
	i2c bus [muxchannel] - show i2c bus info\r\n\
	i2c speed [speed]\r\n\
	i2c mwrite <bus> <dev> <data> - i2c master write\r\n\
	i2c mread <bus> <dev> <len> - i2c master read\r\n";
	printf("%s", usage);
}

static int cmd_i2c(int argc, char *argv[])
{
	I2C_HandleTypeDef *hi2c = NULL;
	
	if (argc < 2)
	{
		_cmd_i2c_usage();
		return -1;
	}
	
	if(strcmp(argv[1], "reset") == 0)	/* 复位i2c总线控制器 */
	{
		if(get_i2c_handle(argv[2], &hi2c) != 0)
			return -1;
		
		i2c_reset(&hi2c2);
		
		printf("i2c reset i2c%s", argv[2]);
	}
	else if(strcmp(argv[1], "bus") == 0)	/* 查看总线 */
	{
		printf("bus %d:\ti2c%d@%x\r\n", 1, 1, *(uint32_t *)&hi2c1);
		printf("bus %d:\ti2c%d@%x", 2, 2, *(uint32_t *)&hi2c2);
	}
	else if(strcmp(argv[1], "speed") == 0)	/* 查看速率 */
	{
		printf("i2c1 current bus speed %d\r\n", hi2c1.Init.ClockSpeed);
		printf("i2c2 current bus speed %d", hi2c2.Init.ClockSpeed);
	}
	else if(strcmp(argv[1], "probe") == 0)	/* 探测设备 */
	{
		for (int i=1; i<128; i++)
		{
			printf("Valid chip addresses:");
			if(HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(i), 2, 2) == HAL_OK)
			{
			  printf("0x%X ", i);
			}
		}
	}
	/* i2c mwrite <bus> <dev> <data> */
	else if(strcmp(argv[1], "mwrite") == 0)	/* 主设备写 */
	{
		if(argc < 5)
		{
			printf("i2c mwrite <bus> <dev> <data>");
			return -1;
		}
		else
		{
			if(get_i2c_handle(argv[2], &hi2c) != 0)
				return -1;
			
			if(HAL_I2C_Master_Transmit(hi2c, atoi(argv[3]), (uint8_t *)argv[4], strlen(argv[4]), 1000) != HAL_OK)
			{
				printf("i2c%d mwrite 0x%x %s error!!!", atoi(argv[2]), atoi(argv[3]), argv[4]);
				return -1;
			}
			printf("i2c%d master write %s  size %d", atoi(argv[2]), argv[4], strlen(argv[3]));
		}
	}
	/* i2c mread <bus> <dev> <len> */
	else if(strcmp(argv[1], "mread") == 0)	/* 主设备读 */
	{
		if(argc < 5)
		{
			printf("i2c mread <bus> <dev> <len>");
			return -1;
		}
		else
		{
			if(get_i2c_handle(argv[2], &hi2c) != 0)
				return -1;
			
			uint8_t *pData = calloc(1, atoi(argv[4]));
			
			if(HAL_I2C_Master_Receive(hi2c, (uint16_t)atoi(argv[3]), pData, (uint16_t)atoi(argv[3]), 50000) != HAL_OK)
			{
				printf("i2c%d mread 0x%x error!!!", atoi(argv[2]), atoi(argv[3]));
				return -1;
			}
			printf("i2c%d master mread 0x%x  size %d:%s", atoi(argv[2]), (uint16_t)atoi(argv[3]), atoi(argv[4]), pData);
		}
		printf("i2c master read(Not yet completed)");
	}
	/* i2c swrite <bus> <dev> <data> */
	else if(strcmp(argv[1], "swrite") == 0)
	{
//		if(argc < 5)
//		{
//			printf("i2c swrite <bus> <data>");
//			return -1;
//		}
//		else
//		{
//			if(get_i2c_handle(argv[2], &hi2c) != 0)
//				return -1;
//			
//			if(HAL_I2C_Slave_Transmit(hi2c, (uint8_t *)atoi(argv[3]), strlen(argv[4]), 1000) != HAL_OK)
//			{
//				printf("i2c%d mwrite 0x%x %s error!!!", atoi(argv[2]), atoi(argv[3]), argv[4]);
//				return -1;
//			}
//			printf("i2c%d master write %s  size %d", atoi(argv[2]), argv[4], strlen(argv[3]));
//		}
		printf("i2c slave write(Not yet completed)");
	}
	else if(strcmp(argv[1], "sread") == 0)
	{
		printf("i2c slave read(Not yet completed)");
	}
	
	return 0;
}

/*********************************/


static int cmd_ctr_q(void* pv)
{
    xcmd_print("this is ctr+q\r\n");
	printf("%s",XCMD_DEFAULT_PROMPT);
    return 0;
}

static int cmd_ctr_c(void* pv)
{
    xcmd_print("^C\r\n");
	printf("%s",XCMD_DEFAULT_PROMPT);
    return 0;
}

static int cmd_ctr_l(void* pv)
{
    xcmd_exec("clear");
	printf("%s",XCMD_DEFAULT_PROMPT);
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
    {"history", cmd_history,     "show history list",        	NULL},
    {"example", cmd_example,     "example [-f|-i|-s] [val]", 	NULL},
    {"delcmd",  cmd_delete_cmd,  "delete cmd [val]",         	NULL},
    {"delkey",  cmd_delete_key,  "delete key [val]",         	NULL},
    {"color",   cmd_print_color, "printf color text",        	NULL},
    {"setvar",  cmd_setvar,      "setvar [var] [val]",       	NULL},
	{"showvar", cmd_showvar,     "showvar [var|var.*]",      	NULL},
	{"getvolt", cmd_getvolt,     "get mcu voltage information:getvolt",      NULL},
	{"top",     cmd_top,         "display mcu usage:top",       NULL},
	{"reset",   cmd_reset,       "reboot the machine",          NULL},
	{"i2c",     cmd_i2c,         "i2c cmd",          			NULL},
	{"uid", 	cmd_showuid,     "showuid",      				NULL},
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
