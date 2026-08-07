#include "platform/platform_time.h"

#include "config/project_config.h"
#include "fsl_common.h"

static volatile uint32_t s_milliseconds;

project_status_t PlatformTime_Init(void)
{
    s_milliseconds = 0U;

    if (SysTick_Config(SystemCoreClock / PROJECT_SYSTICK_HZ) != 0U)
    {
        return kProjectStatus_HardwareError;
    }

    return kProjectStatus_Ok;
}

uint32_t PlatformTime_GetMilliseconds(void)
{
    return s_milliseconds;
}

void SysTick_Handler(void)
{
    s_milliseconds++;
}
