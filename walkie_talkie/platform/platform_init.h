#ifndef PLATFORM_INIT_H
#define PLATFORM_INIT_H

#include "common/project_status.h"

project_status_t Platform_InitAudioCaptureRouting(void);
project_status_t Platform_InitAudioPlaybackRouting(void);
project_status_t Platform_InitRadioRouting(void);

#endif /* PLATFORM_INIT_H */
