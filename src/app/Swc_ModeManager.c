#include "Swc_ModeManager.h"

static bool s_prevSw2 = false;
static bool s_prevSw3 = false;

void Swc_ModeManager_Run50ms(void)
{
	Led_ColorType color = LED_COLOR_RED;
	bool s_currSw2 = Rte_Call_IoHwAb_IsButtonPressed(IOHWAB_BTN_SW2);
	if (s_prevSw2==false && s_currSw2){
		color = (Led_ColorType)(((uint8_t)Rte_Read_LedColor() + 1U) % 3U);
		Rte_Write_LedColor(color);
	}
	s_prevSw2 = s_currSw2;
	bool s_currSw3 = Rte_Call_IoHwAb_IsButtonPressed(IOHWAB_BTN_SW3);
		if (s_prevSw3==false && s_currSw3){
			color = (Led_ColorType)(((uint8_t)Rte_Read_LedColor() + 2U) % 3U);
			Rte_Write_LedColor(color);
		}
		s_prevSw3 = s_currSw3;


}
