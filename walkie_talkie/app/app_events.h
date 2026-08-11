#ifndef APP_EVENTS_H
#define APP_EVENTS_H

#include <stdint.h>

typedef enum
{
    kAppEvent_None              = 0U,
    kAppEvent_AudioCaptureReady = (1UL << 0),
    kAppEvent_UartTxDone        = (1UL << 1),
    kAppEvent_FaultPending      = (1UL << 2),
    kAppEvent_AudioPlaybackNeeded = (1UL << 3)
} app_event_t;

void AppEvents_Reset(void);
void AppEvents_PublishFromIsr(app_event_t event);
void AppEvents_Publish(app_event_t event);
uint32_t AppEvents_TakeAll(void);

#endif /* APP_EVENTS_H */
