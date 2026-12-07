#include "Swc_ThermalMonitor.h"

volatile uint32_t g_thermalRunCount = 0U;

void Swc_ThermalMonitor_Run100ms(void)
{
	g_thermalRunCount++;
}
