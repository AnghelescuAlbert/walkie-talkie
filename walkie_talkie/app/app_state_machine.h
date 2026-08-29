#ifndef APP_STATE_MACHINE_H
#define APP_STATE_MACHINE_H

#include <stdbool.h>

#include "common/project_status.h"

typedef enum
{
    kAppState_Startup = 0,
    kAppState_Idle,
    kAppState_Transmit,
    kAppState_ReceivePlayback,
    kAppState_Draining,
    kAppState_FaultMuted
} app_state_t;

typedef struct
{
    app_state_t state;
} app_state_machine_t;

void AppStateMachine_Init(app_state_machine_t *self);
project_status_t AppStateMachine_Transition(app_state_machine_t *self, app_state_t next);
app_state_t AppStateMachine_Get(const app_state_machine_t *self);

#endif /* APP_STATE_MACHINE_H */
