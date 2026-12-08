#include "Fxls8964.h"
#include "CDD_I2c.h"

/*==================================================================================================
 * FXLS8964AF 3-Axis Accelerometer (ECUAL Driver)
 *
 * Note on FRDM-A-S32K344 hardware:
 *   On boards where U17 (FXLS8964AF) is populated on LPI2C_1 (0x18 / 0x19), this driver configures
 *   +/-4g Active mode and burst-reads live 12-bit X/Y/Z acceleration in milli-g.
 *   On boards where U17 is unpopulated (DNP), probe attempts cap at FXLS8964_MAX_PROBES so the
 *   shared LPI2C_1 bus is not spammed with NACKs, and IoHwAb provides a deterministic fallback.
 *================================================================================================*/

#define FXLS8964_ADDR_SA0_LOW       (0x18U)
#define FXLS8964_ADDR_SA0_HIGH      (0x19U)

#define FXLS8964_REG_OUT_X_LSB      (0x04U)
#define FXLS8964_REG_WHO_AM_I       (0x13U)
#define FXLS8964_REG_SENS_CONFIG1   (0x15U)

#define FXLS8964_WHO_AM_I_EXPECTED  (0x84U)
#define FXLS8964_CFG_STANDBY_4G     (0x02U)  /* FSR = 01 (+/-4g), ACTIVE = 0 (Standby) */
#define FXLS8964_CFG_ACTIVE_4G      (0x03U)  /* FSR = 01 (+/-4g), ACTIVE = 1 (Active)  */
#define FXLS8964_MAX_PROBES         (3U)

static uint8_t s_fxlsAddr        = FXLS8964_ADDR_SA0_LOW;
static bool    s_fxlsInitialized = false;
static uint8_t s_probeTries      = 0U;

static bool Fxls_ReadRegsAddr(uint8_t addr7, uint8_t regAddr, uint8_t *rxBuf, uint32_t rxLen)
{
    I2c_RequestType req = { 0 };

    req.SlaveAddress         = addr7;
    req.BitsSlaveAddressSize = FALSE;
    req.ExpectNack           = FALSE;
    req.RepeatedStart        = TRUE;
    req.BufferSize           = 1U;
    req.DataDirection        = I2C_SEND_DATA;
    req.DataBuffer           = &regAddr;

    if (I2c_SyncTransmit(I2cChannel_0, &req) != E_OK)
    {
        return false;
    }

    req.RepeatedStart        = FALSE;
    req.BufferSize           = rxLen;
    req.DataDirection        = I2C_RECEIVE_DATA;
    req.DataBuffer           = rxBuf;

    return (I2c_SyncTransmit(I2cChannel_0, &req) == E_OK);
}

static bool Fxls_WriteReg(uint8_t addr7, uint8_t regAddr, uint8_t value)
{
    uint8_t tx[2U] = { regAddr, value };
    I2c_RequestType req = { 0 };

    req.SlaveAddress         = addr7;
    req.BitsSlaveAddressSize = FALSE;
    req.ExpectNack           = FALSE;
    req.RepeatedStart        = FALSE;
    req.BufferSize           = 2U;
    req.DataDirection        = I2C_SEND_DATA;
    req.DataBuffer           = tx;

    return (I2c_SyncTransmit(I2cChannel_0, &req) == E_OK);
}

static int16_t Fxls_UnpackAxisMg(uint8_t lsb, uint8_t msb)
{
    uint16_t u12   = (uint16_t)lsb | ((uint16_t)msb << 8U);
    int16_t  raw12 = (int16_t)((int16_t)(u12 << 4U) >> 4);

    /* +/-4g sensitivity: 4000 mg / 2048 counts = 125 / 64 mg per LSB */
    return (int16_t)(((int32_t)raw12 * 125) / 64);
}

bool Fxls8964_Init(void)
{
    uint8_t val = 0U;

    if (s_probeTries >= FXLS8964_MAX_PROBES)
    {
        return false;
    }
    s_probeTries++;

    if (Fxls_ReadRegsAddr(FXLS8964_ADDR_SA0_LOW, FXLS8964_REG_WHO_AM_I, &val, 1U))
    {
        s_fxlsAddr = FXLS8964_ADDR_SA0_LOW;
    }
    else if (Fxls_ReadRegsAddr(FXLS8964_ADDR_SA0_HIGH, FXLS8964_REG_WHO_AM_I, &val, 1U))
    {
        s_fxlsAddr = FXLS8964_ADDR_SA0_HIGH;
    }
    else
    {
        return false;
    }

    if (val != FXLS8964_WHO_AM_I_EXPECTED)
    {
        return false;
    }

    if (!Fxls_WriteReg(s_fxlsAddr, FXLS8964_REG_SENS_CONFIG1, FXLS8964_CFG_STANDBY_4G))
    {
        return false;
    }

    if (!Fxls_WriteReg(s_fxlsAddr, FXLS8964_REG_SENS_CONFIG1, FXLS8964_CFG_ACTIVE_4G))
    {
        return false;
    }

    s_fxlsInitialized = true;
    return true;
}

bool Fxls8964_IsPresent(void)
{
    return s_fxlsInitialized;
}

bool Fxls8964_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg)
{
    uint8_t rx[6U] = { 0U };

    if ((axMg == NULL_PTR) || (ayMg == NULL_PTR) || (azMg == NULL_PTR))
    {
        return false;
    }

    if (!s_fxlsInitialized)
    {
        if (!Fxls8964_Init())
        {
            return false;
        }
    }

    if (!Fxls_ReadRegsAddr(s_fxlsAddr, FXLS8964_REG_OUT_X_LSB, rx, 6U))
    {
        return false;
    }

    *axMg = Fxls_UnpackAxisMg(rx[0U], rx[1U]);
    *ayMg = Fxls_UnpackAxisMg(rx[2U], rx[3U]);
    *azMg = Fxls_UnpackAxisMg(rx[4U], rx[5U]);
    return true;
}
