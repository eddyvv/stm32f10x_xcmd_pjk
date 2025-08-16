/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    i2c.h
  * @brief   This file contains all the function prototypes for
  *          the i2c.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __I2C_H__
#define __I2C_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern I2C_HandleTypeDef hi2c1;

extern I2C_HandleTypeDef hi2c2;

/* USER CODE BEGIN Private defines */

typedef struct I2C_Buf
{
	uint8_t *RxBuf;
	uint32_t RxLen;
	
	uint8_t *TxBuf;
	uint8_t *TxLen;
} I2C_BufTypedef;

typedef struct I2C_App
{
	
	I2C_BufTypedef i2c[2];
	
} I2C_AppTypedef;

extern I2C_AppTypedef I2CIns;
	
/* USER CODE END Private defines */

void MX_I2C1_Init(void);
void MX_I2C2_Init(void);

/* USER CODE BEGIN Prototypes */
extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;
void I2C_InstanceInit(I2C_AppTypedef *i2cins);
void i2c_reset(I2C_HandleTypeDef *hi2c);
int get_i2c_handle(const char *bus_str, I2C_HandleTypeDef **hi2c_ptr);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __I2C_H__ */

