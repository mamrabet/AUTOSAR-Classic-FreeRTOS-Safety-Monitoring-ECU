#include "Swc_HmiLed.h"

static uint8_t s_tickCount = 0U;
static bool s_ledOn = false;

void Swc_HmiLed_Run50ms(void)
{
	s_tickCount++;
	if (s_tickCount >= 10){
		s_tickCount=0;
		s_ledOn = !s_ledOn;
	}
	Rte_Call_IoHwAb_SetLed(Rte_Read_LedColor(), s_ledOn);

}
