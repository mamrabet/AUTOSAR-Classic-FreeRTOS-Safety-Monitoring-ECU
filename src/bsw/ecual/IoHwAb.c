#include "IoHwAb.h"
#include "Dio.h"

#define BTN_PRESSED STD_HIGH

void IoHwAb_Init(void){
    /* Turn all 3 channels OFF first so colors never overlap */
    Dio_WriteChannel(DioConf_DioChannel_LED_RED,   STD_LOW);
    Dio_WriteChannel(DioConf_DioChannel_LED_GREEN, STD_LOW);
    Dio_WriteChannel(DioConf_DioChannel_LED_BLUE,  STD_LOW);
}
void IoHwAb_SetLed(Led_ColorType color, bool isOn){

	Dio_WriteChannel(DioConf_DioChannel_LED_RED,   STD_LOW);
	Dio_WriteChannel(DioConf_DioChannel_LED_GREEN, STD_LOW);
	Dio_WriteChannel(DioConf_DioChannel_LED_BLUE,  STD_LOW);
    if (isOn)
    {
        switch (color)
        {
            case LED_COLOR_RED:
                Dio_WriteChannel(DioConf_DioChannel_LED_RED, STD_HIGH);
                break;
            case LED_COLOR_GREEN:
                Dio_WriteChannel(DioConf_DioChannel_LED_GREEN, STD_HIGH);
                break;
            case LED_COLOR_BLUE:
                Dio_WriteChannel(DioConf_DioChannel_LED_BLUE, STD_HIGH);
                break;
            default:
                /* Invalid color index: keep LED off */
                break;
        }
    }
}

bool IoHwAb_IsButtonPressed(IoHwAb_ButtonIdType btnId){

	Dio_LevelType currSw2;
	Dio_LevelType currSw3;
	switch (btnId)
     {
         case IOHWAB_BTN_SW2:
        	 currSw2 = Dio_ReadChannel(DioConf_DioChannel_BTN_SW2);
        	 return (currSw2 == BTN_PRESSED);
             break;
         case IOHWAB_BTN_SW3:
        	 currSw3 = Dio_ReadChannel(DioConf_DioChannel_BTN_SW3);
        	 return (currSw3 == BTN_PRESSED);
             break;
         default:
        	 return false;
             break;
     }

}
