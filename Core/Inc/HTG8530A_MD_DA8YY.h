#ifndef HTG8530A_MD_DA8YY
#define HTG8530A_MD_DA8YY

#ifdef __cplusplus
extern "C" {
#endif
	#include <stdint.h>
	
/* 写操作 */
#define OPTICAL_MODULE_WRITE_ADDRESS 0xA0
/* 读操作 */
#define OPTICAL_MODULE_READ_ADDRESS 0xA1

	
#define RECV_CH_SD_REG           0x03	/* 接收通道SD寄存器 */
#define TEMPERATURE_ALARM_REG    0x06	/* 温度告警寄存器 */
#define VOLTAGE_ALARM_REG        0x07	/* 电压告警寄存器 */
	
#define MODULE_TEMPERATURE_MONITORING_MSB_REG 0x16	/* 电压告警寄存器MSB */
#define MODULE_TEMPERATURE_MONITORING_LSB_REG 0x17	/* 电压告警寄存器LSB */
#define MODULE_VOLTAGE_MONITORING_MSB_REG 0x1A	/* 电压告警寄存器MSB */
#define MODULE_VOLTAGE_MONITORING_LSB_REG 0x1B	/* 电压告警寄存器LSB */
	
#define OPTICAL_CH1_RX_POWER_MONITIRING_REG 0x22	/* 通道1RX光功率监控 双字节 */
#define OPTICAL_CH2_RX_POWER_MONITIRING_REG 0x24	/* 通道2RX光功率监控 双字节 */
#define OPTICAL_CH3_RX_POWER_MONITIRING_REG 0x26	/* 通道3RX光功率监控 双字节 */
#define OPTICAL_CH4_RX_POWER_MONITIRING_REG 0x28	/* 通道4RX光功率监控 双字节 */

#define OPTICAL_CH1_TX_POWER_MONITIRING_REG 0x32	/* 通道1TX光功率监控 双字节 */
#define OPTICAL_CH2_TX_POWER_MONITIRING_REG 0x34	/* 通道2TX光功率监控 双字节 */
#define OPTICAL_CH3_TX_POWER_MONITIRING_REG 0x36	/* 通道3TX光功率监控 双字节 */
#define OPTICAL_CH4_TX_POWER_MONITIRING_REG 0x38	/* 通道4TX光功率监控 双字节 */

/* 光功率转换 */
#define OPTICAL_POWER_CONVERSION(P_MSB,P_LSB)	((P_MSB)*256 + P_LSB)	/* 单位0.01dBm */



void OPTICAL_ReadByte(uint8_t optAddr, uint8_t *mData, uint16_t Size);


#ifdef __cplusplus
}
#endif

#endif /* HTG8530A_MD_DA8YY */
