#ifndef P3T1750_H
#define P3T1750_H

/*==================================================================================================
 * P3t1750.h (BSW ECUAL — NXP P3T1750DP I2C Digital Temperature Sensor Driver)
 *
 * Interfaces with onboard U18 (7-bit I2C address 0x48 on LPI2C_1) to read the 12-bit signed
 * temperature register (0.0625 degC/LSB) and return temperature in tenths of degC (deci-degC).
 * Caller (IoHwAb) must hold s_i2cMutex before invoking.
 *================================================================================================*/

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief  Reads ambient board temperature from P3T1750DP.
 * @param[out] outDeciC  Temperature in tenths of degC (e.g., 312 = 31.2 degC).
 * @return true on I2C ACK and valid transfer, false on bus error/NACK.
 */
bool P3t1750_ReadTempDeciC(int16_t *outDeciC);

#endif /* P3T1750_H */
