#include "P3t1750.h"
#include "CDD_I2c.h"

/*==================================================================================================
 * P3T1750DP I2C Digital Temperature Sensor (ECUAL Driver)
 *
 * From UM12406 & P3T1750DP datasheet:
 *   - 8-bit write address is 0x90 -> 7-bit I2C address = (0x90 >> 1) = 0x48.
 *   - Temperature register address = 0x00 (2 bytes, Big-Endian: MSB first, LSB second).
 *   - Format: 12-bit signed two's complement, left-aligned in the 16-bit word (bits 15..4).
 *   - Resolution: 0.0625 degC per LSB (= 1/16 degC).
 *     To return tenths of degC (deci-degC) using integer math:
 *       deciC = (raw12 * 10) / 16
 *================================================================================================*/

#define P3T1750_I2C_ADDR_7BIT   (0x48U)
#define P3T1750_REG_TEMP        (0x00U)

/**
 * @brief  Write 1-byte register pointer with Repeated START, then read rxLen bytes.
 */
static bool P3t1750_ReadRegs(uint8_t regAddr, uint8_t *rxBuf, uint32_t rxLen)
{
    I2c_RequestType req = { 0 };

    /* Step 1: Send the target register address; keep bus ownership (RepeatedStart = TRUE) */
    req.SlaveAddress         = P3T1750_I2C_ADDR_7BIT;
    req.BitsSlaveAddressSize = FALSE;            /* 7-bit slave addressing */
    req.ExpectNack           = FALSE;
    req.RepeatedStart        = TRUE;             /* Do not send STOP between write & read */
    req.BufferSize           = 1U;
    req.DataDirection        = I2C_SEND_DATA;
    req.DataBuffer           = &regAddr;

    if (I2c_SyncTransmit(I2cChannel_0, &req) != E_OK)
    {
        return false;
    }

    /* Step 2: Read the requested bytes and release the bus (RepeatedStart = FALSE -> STOP) */
    req.RepeatedStart        = FALSE;
    req.BufferSize           = rxLen;
    req.DataDirection        = I2C_RECEIVE_DATA;
    req.DataBuffer           = rxBuf;

    return (I2c_SyncTransmit(I2cChannel_0, &req) == E_OK);
}

bool P3t1750_ReadTempDeciC(int16_t *outDeciC)
{
    uint8_t rx[2U] = { 0U, 0U };
    int16_t raw16;
    int16_t raw12;

    if (outDeciC == NULL_PTR)
    {
        return false;
    }

    if (!P3t1750_ReadRegs(P3T1750_REG_TEMP, rx, 2U))
    {
        return false;
    }

    /* Big-Endian combine: rx[0] is MSB (bits 15..8), rx[1] is LSB (bits 7..0).
     * Arithmetic right shift by 4 preserves the sign bit for negative temperatures. */
    raw16 = (int16_t)(((uint16_t)rx[0U] << 8U) | (uint16_t)rx[1U]);
    raw12 = (int16_t)(raw16 >> 4);

    /* 1 LSB = 1/16 degC -> tenths of degC = (raw12 * 10) / 16 */
    *outDeciC = (int16_t)(((int32_t)raw12 * 10) / 16);
    return true;
}
