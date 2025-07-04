/**
 * @file shell_port.c
 * @author Letter (NevermindZZT@gmail.com)
 * @brief 
 * @version 0.1
 * @date 2019-02-22
 * 
 * @copyright (c) 2019 Letter
 * 
 */

#include "FreeRTOS.h"
#include "task.h"
#include "shell.h"
#include "stm32f1xx_hal.h"
#include "usart.h"
#include "semphr.h"
#include "log.h"
Shell shell;
char shellBuffer[512];

static SemaphoreHandle_t shellMutex;

/**
 * @brief 用户shell写
 * 
 * @param data 数据
 * @param len 数据长度
 * 
 * @return short 实际写入的数据长度
 */
short userShellWrite(char *data, unsigned short len)
{
    HAL_UART_Transmit(&huart3, (uint8_t *)data, len, 0x1FF);
    return len;
}


/**
 * @brief 用户shell读
 * 
 * @param data 数据
 * @param len 数据长度
 * 
 * @return short 实际读取到
 */
short userShellRead(char *data, unsigned short len)
{
    if (HAL_UART_Receive(&huart3, (uint8_t *)data, len, 0x1FF) != HAL_OK)
		{
    	return 0;
    }
		else
		{
    	return 1;
    }
}

/**
 * @brief 用户shell上锁
 * 
 * @param shell shell
 * 
 * @return int 0
 */
int userShellLock(Shell *shell)
{
    xSemaphoreTakeRecursive(shellMutex, portMAX_DELAY);
    return 0;
}

/**
 * @brief 用户shell解锁
 * 
 * @param shell shell
 * 
 * @return int 0
 */
int userShellUnlock(Shell *shell)
{
    xSemaphoreGiveRecursive(shellMutex);
    return 0;
}

//使用尾行模式
void uartLogWrite(char *buffer, short len);
// level 显示的日志等级，高于level的等级不显示，具体的日志等级可以看log.h文件
Log uartLog = {
	.write = uartLogWrite,
	.active = LOG_ENABLE,
	.level = LOG_DEBUG
};

void uartLogWrite(char *buffer, short len)
{
	if (uartLog.shell)
	{
		shellWriteEndLine(uartLog.shell, buffer, len);
	}
}

void LOG_Test()
{
  uint8_t i[4] = {0, 1, 2,3};
  logPrintln("logPrintln = %d", 2);
  logError("logError");
  logWarning("logWarning");
  logInfo("logInfo");
  
  logAssert(1>2, logDebug("logDebug"));
  logHexDumpAll(i, 4);
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0)|SHELL_CMD_TYPE (SHELL_TYPE_CMD_MAIN), LOG_Test, LOG_Test, "LOG_Test");

/**
 * @brief 用户shell初始化
 * 
 */
void userShellInit(void)
{
    shellMutex = xSemaphoreCreateMutex();

    shell.write = userShellWrite;
    shell.read = userShellRead;
#if SHELL_USING_LOCK == 1
    shell.lock = userShellLock;
    shell.unlock = userShellUnlock;
#endif
    shellInit(&shell, shellBuffer, 512);
	//添加log初始化
		logRegister(&uartLog, &shell);
    /*if (xTaskCreate(shellTask, "shell", 256, &shell, 5, NULL) != pdPASS)
    {
        logError("shell task creat failed");
    }
	*/
}
//CEVENT_EXPORT(EVENT_INIT_STAGE2, userShellInit);

