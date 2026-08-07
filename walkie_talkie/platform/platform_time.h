#ifndef PLATFORM_TIME_H
#define PLATFORM_TIME_H

#include <stdint.h>

#include "common/project_status.h"

project_status_t PlatformTime_Init(void);
uint32_t PlatformTime_GetMilliseconds(void);

#endif /* PLATFORM_TIME_H */
