#include "Swc_ImpactDetect.h"

volatile uint32_t g_impactRunCount = 0U;

void Swc_ImpactDetect_Run10ms(void)
{
	g_impactRunCount++;
}
