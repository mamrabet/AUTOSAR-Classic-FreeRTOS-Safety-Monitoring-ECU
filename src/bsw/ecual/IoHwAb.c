#include "IoHwAb.h"
#include "Dio.h"
#include "Pwm.h"
#include "Adc.h"
#include "P3t1750.h"
#include "Fxls8964.h"
#include "FreeRTOS.h"
#include "semphr.h"

#define BTN_PRESSED             STD_HIGH
#define PWM_DUTY_100_PCT        (0x8000U)   /* AUTOSAR Pwm: 0x0000 = 0%, 0x8000 = 100% */
#define ADC_MAX_RAW_14BIT       (16383U)    /* Matches ADC_SAR_IP_RESOLUTION_14 */
#define SIM_IMPACT_PULSE_TICKS  (5U)        /* 5 x 10 ms = 50 ms simulated 3.5g crash pulse */
#define SIM_IMPACT_X_MG         (3500)      /* 3.5g horizontal impact acceleration */
#define SIM_GRAVITY_Z_MG        (1000)      /* 1.0g vertical resting gravity */
#define SIM_SENSOR_FAULT_TICKS  (3U)        /* 3 x 100 ms = 300 ms out-of-range temp pulse */
#define SIM_SENSOR_FAULT_DECIC  (1500)      /* +150.0 degC (> +125.0 degC plausibility max) */

static Adc_ValueGroupType s_adcPotBuffer       = 0U;
/* Mutex serializing access to the shared LPI2C_1 bus across Task_10ms and Task_100ms */
static SemaphoreHandle_t  s_i2cMutex           = NULL;
/* Remaining 10 ms samples of simulated crash pulse (used when U17 FXLS8964AF is DNP) */
static volatile uint8_t   s_simImpactTicksLeft = 0U;
/* Remaining 100 ms samples of simulated out-of-range temperature sensor fault */
static volatile uint8_t   s_simSensorFaultTicksLeft = 0U;

static uint16 PctToPwmDuty(uint8_t pct)
{
    if (pct > 100U)
    {
        pct = 100U;
    }
    return (uint16)(((uint32)pct * PWM_DUTY_100_PCT) / 100U);
}

void IoHwAb_Init(void)
{
    (void)Adc_SetupResultBuffer(AdcConf_AdcGroup_AdcGroup_Pot, &s_adcPotBuffer);
    IoHwAb_SetLedRgb(0U, 0U, 0U);
    Dio_WriteChannel(DioConf_DioChannel_ACC_WAKE_UP, STD_LOW);
    s_i2cMutex = xSemaphoreCreateMutex();
}

void IoHwAb_SetLedRgb(uint8_t redPct, uint8_t greenPct, uint8_t bluePct)
{
    Pwm_SetDutyCycle(PwmConf_PwmChannel_PWM_LED_RED,   PctToPwmDuty(redPct));
    Pwm_SetDutyCycle(PwmConf_PwmChannel_PWM_LED_GREEN, PctToPwmDuty(greenPct));
    Pwm_SetDutyCycle(PwmConf_PwmChannel_PWM_LED_BLUE,  PctToPwmDuty(bluePct));
}

void IoHwAb_SetLed(Led_ColorType color, bool isOn)
{
    if (!isOn)
    {
        IoHwAb_SetLedRgb(0U, 0U, 0U);
        return;
    }

    switch (color)
    {
        case LED_COLOR_RED:   IoHwAb_SetLedRgb(100U, 0U, 0U); break;
        case LED_COLOR_GREEN: IoHwAb_SetLedRgb(0U, 100U, 0U); break;
        case LED_COLOR_BLUE:  IoHwAb_SetLedRgb(0U, 0U, 100U); break;
        default:              IoHwAb_SetLedRgb(0U, 0U, 0U);   break;
    }
}

bool IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId)
{
    Dio_LevelType level;

    switch (btnId)
    {
        case IOHWAB_BTN_SW2:
            level = Dio_ReadChannel(DioConf_DioChannel_BTN_SW2);
            return (level == BTN_PRESSED);
        case IOHWAB_BTN_SW3:
            level = Dio_ReadChannel(DioConf_DioChannel_BTN_SW3);
            return (level == BTN_PRESSED);
        default:
            return false;
    }
}

uint8_t IoHwAb_ReadLoadPercent(void)
{
    Adc_ValueGroupType rawVal = 0U;
    uint32_t timeout = 10000U;

    Adc_StartGroupConversion(AdcConf_AdcGroup_AdcGroup_Pot);
    while ((Adc_ReadGroup(AdcConf_AdcGroup_AdcGroup_Pot, &rawVal) != E_OK) && (timeout > 0U))
    {
        timeout--;
    }

    if (rawVal > ADC_MAX_RAW_14BIT)
    {
        rawVal = ADC_MAX_RAW_14BIT;
    }
    return (uint8_t)(((uint32_t)rawVal * 100U) / ADC_MAX_RAW_14BIT);
}

bool IoHwAb_ReadTempDeciC(int16_t *outDeciC)
{
    bool ok = false;

    if (s_simSensorFaultTicksLeft > 0U)
    {
        s_simSensorFaultTicksLeft--;
        if (outDeciC != NULL)
        {
            *outDeciC = SIM_SENSOR_FAULT_DECIC;
        }
        return true;
    }

    if ((s_i2cMutex != NULL) && (xSemaphoreTake(s_i2cMutex, portMAX_DELAY) == pdTRUE))
    {
        ok = P3t1750_ReadTempDeciC(outDeciC);
        xSemaphoreGive(s_i2cMutex);
    }
    return ok;
}

void IoHwAb_TriggerSimulatedImpact(void)
{
    s_simImpactTicksLeft = SIM_IMPACT_PULSE_TICKS;
}

void IoHwAb_TriggerSimulatedSensorFault(void)
{
    s_simSensorFaultTicksLeft = SIM_SENSOR_FAULT_TICKS;
}

bool IoHwAb_ReadAccelMg(int16_t *axMg, int16_t *ayMg, int16_t *azMg)
{
    static uint8_t s_bootStep = 0U;
    bool hwOk = false;

    if ((axMg == NULL) || (ayMg == NULL) || (azMg == NULL))
    {
        return false;
    }

    /* Non-blocking WAKE_UP edge pulse + 20 ms T_BOOT delay for FXLS8964AF */
    if (s_bootStep == 0U)
    {
        Dio_WriteChannel(DioConf_DioChannel_ACC_WAKE_UP, STD_HIGH);
        s_bootStep++;
    }
    else if (s_bootStep == 1U)
    {
        Dio_WriteChannel(DioConf_DioChannel_ACC_WAKE_UP, STD_LOW);
        s_bootStep++;
    }
    else if (s_bootStep < 4U)
    {
        s_bootStep++;
    }
    else if ((s_i2cMutex != NULL) && (xSemaphoreTake(s_i2cMutex, portMAX_DELAY) == pdTRUE))
    {
        hwOk = Fxls8964_ReadAccelMg(axMg, ayMg, azMg);
        xSemaphoreGive(s_i2cMutex);
    }

    /* If U17 is unpopulated (DNP) or simulated impact is active, supply deterministic 3-axis data */
    if ((!hwOk) || (s_simImpactTicksLeft > 0U))
    {
        if (s_simImpactTicksLeft > 0U)
        {
            s_simImpactTicksLeft--;
            *axMg = SIM_IMPACT_X_MG;
            *ayMg = 0;
            *azMg = SIM_GRAVITY_Z_MG;
        }
        else
        {
            *axMg = 0;
            *ayMg = 0;
            *azMg = SIM_GRAVITY_Z_MG;
        }
        return true;
    }

    return true;
}
