#ifndef OS_TASKS_H
#define OS_TASKS_H

/*==================================================================================================
 * Os_Tasks.h (OS Layer — FreeRTOS Task Creation & Scheduler Launch)
 *
 * Creates the ECU's real-time tasks (Task_10ms, Task_50ms, Task_100ms, Task_Cli), registers them
 * with PerfBench for stack watermark monitoring, and starts the preemptive FreeRTOS scheduler.
 *================================================================================================*/

void Os_Tasks_InitAndStart(void);

#endif /* OS_TASKS_H */
