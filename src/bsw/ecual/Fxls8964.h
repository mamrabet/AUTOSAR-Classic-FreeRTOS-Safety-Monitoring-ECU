#ifndef FXLS8964_H
#define FXLS8964_H

/*==================================================================================================
 * Fxls8964.h (BSW ECUAL — NXP FXLS8964AF 3-Axis I2C Accelerometer Driver)
 *
 * Interfaces with U17 (7-bit I2C address 0x18 on LPI2C_1) to verify WHO_AM_I (0x84), configure
 * +/-4g full-scale active mode, and read 12-bit signed X/Y/Z accelerations in milli-g (mg).
 * Caller (IoHwAb) must hold s_i2cMutex before invoking.
 *================================================================================================*/

#include <stdint.h>
#include <stdbool.h>

bool Fxls8964_Init(void);
bool Fxls8964_IsPresent(void);
bool Fxls8964_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg);

#endif /* FXLS8964_H */
