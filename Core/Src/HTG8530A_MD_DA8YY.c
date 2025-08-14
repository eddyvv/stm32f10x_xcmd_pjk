#include "HTG8530A_MD_DA8YY.h"
#include "i2c.h"

/**
  * @brief  Write a data byte to OPTICAL.
  * @param  devAddr: OPTICAL device address
  *         ee10bAddr: OPTICAL data address
  *         eeData: OPTICAL data
  * @retval None
  */
void OPTICAL_WriteByte(uint8_t optAddr, uint8_t memData)
{
    uint8_t i2cData[2];

    i2cData[0] = OPTICAL_MODULE_WRITE_ADDRESS;
    /* The rest of OPTICAL address */
    i2cData[1] = (uint8_t)optAddr;

    /* Transmit device address + write followed by word address and a data byte
     * to be stored in OPTICAL */
    if (HAL_I2C_Master_Transmit(&hi2c2, i2cData[0], &i2cData[1], 1, 1000)
            != HAL_OK)
    {
        Error_Handler();
    }
    /* Wait for the end of the transfer */
    while (HAL_I2C_GetState(&hi2c2) != HAL_I2C_STATE_READY);
}

/**
  * @brief  Read a data byte from OPTICAL.
  * @param  optAddr: OPTICAL device address
  *         mData: OPTICAL data pointer
  *         Size: data len
  * @retval None
  */
void OPTICAL_ReadByte(uint8_t optAddr, uint8_t *mData, uint16_t Size)
{
    uint8_t i2cData[2];

    i2cData[0] = OPTICAL_MODULE_WRITE_ADDRESS;
    i2cData[1] = (uint8_t)optAddr;

    if (HAL_I2C_Master_Transmit(&hi2c2, i2cData[0], &i2cData[1], 1, 1000)
            != HAL_OK)
    {
        Error_Handler();
    }
	
    while (HAL_I2C_GetState(&hi2c2) != HAL_I2C_STATE_READY);	
	
    i2cData[0] = OPTICAL_MODULE_READ_ADDRESS;

    if (HAL_I2C_Master_Receive(&hi2c2, i2cData[0], mData, Size, 1000)
            != HAL_OK)
    {
        Error_Handler();
    }
	
    while (HAL_I2C_GetState(&hi2c2) != HAL_I2C_STATE_READY);
}


