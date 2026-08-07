#include "app/app_state_machine.h"

#include <stddef.h>

static bool AppStateMachine_IsAllowed(app_state_t current, app_state_t next)
{
    if (next == kAppState_FaultMuted)
    {
        return true;
    }

    switch (current)
    {
        case kAppState_Startup:
            return next == kAppState_Idle;
        case kAppState_Idle:
            return next == kAppState_Transmit;
        case kAppState_Transmit:
            return next == kAppState_Draining;
        case kAppState_Draining:
            return next == kAppState_Idle;
        case kAppState_FaultMuted:
        default:
            return false;
    }
}

void AppStateMachine_Init(app_state_machine_t *self)
{
    if (self != NULL)
    {
        self->state = kAppState_Startup;
    }
}

project_status_t AppStateMachine_Transition(app_state_machine_t *self, app_state_t next)
{
    if (self == NULL)
    {
        return kProjectStatus_InvalidArgument;
    }
    if (!AppStateMachine_IsAllowed(self->state, next))
    {
        return kProjectStatus_InvalidArgument;
    }

    self->state = next;
    return kProjectStatus_Ok;
}

app_state_t AppStateMachine_Get(const app_state_machine_t *self)
{
    return (self == NULL) ? kAppState_FaultMuted : self->state;
}
