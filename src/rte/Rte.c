#include "Rte.h"
#include "IoHwAb.h"
#include "FreeRTOS.h"
#include "semphr.h"


static SemaphoreHandle_t s_rteMutex;
static Ecu_ModeType s_systemMode = ECU_MODE_NORMAL;
static Led_ColorType s_ledColor = LED_COLOR_RED;

void Rte_Init(void){
	s_rteMutex = xSemaphoreCreateMutex();
}


void Rte_Write_SystemMode(Ecu_ModeType mode){
	if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE) {
		s_systemMode = mode;
	    xSemaphoreGive(s_rteMutex);
}
}

Ecu_ModeType Rte_Read_SystemMode(void){
	Ecu_ModeType curr_mode = ECU_MODE_INIT;
	if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE) {
		    curr_mode = s_systemMode;
			xSemaphoreGive(s_rteMutex);

	    }
	return curr_mode;
}
void Rte_Write_LedColor(Led_ColorType color){
	if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE) {
		s_ledColor = color;
		xSemaphoreGive(s_rteMutex);
    }
}
Led_ColorType Rte_Read_LedColor(void){
	Led_ColorType  curr_color = LED_COLOR_RED;
	if (xSemaphoreTake(s_rteMutex, portMAX_DELAY) == pdTRUE) {
		curr_color = s_ledColor;
				xSemaphoreGive(s_rteMutex);

		    }
	return curr_color;
}
void Rte_Call_IoHwAb_SetLed(Led_ColorType color, bool isOn){
	IoHwAb_SetLed(color, isOn);
}
bool Rte_Call_IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId){
	return IoHwAb_IsButtonPressed(btnId);
}
