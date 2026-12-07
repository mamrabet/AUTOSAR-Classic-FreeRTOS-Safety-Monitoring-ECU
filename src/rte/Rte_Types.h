#ifndef RTE_TYPES_H
#define RTE_TYPES_H

#include <stdint.h>
#include <stdbool.h>

typedef enum { ECU_MODE_INIT = 0, ECU_MODE_NORMAL, ECU_MODE_ECO, ECU_MODE_WARNING, ECU_MODE_SAFE_STATE } Ecu_ModeType;
typedef enum { LED_COLOR_RED = 0, LED_COLOR_GREEN, LED_COLOR_BLUE } Led_ColorType;
typedef enum { IOHWAB_BTN_SW2 = 0, IOHWAB_BTN_SW3 } IoHwAb_ButtonIdType;

#endif /* RTE_TYPES_H */
