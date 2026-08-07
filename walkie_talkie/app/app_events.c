#include "app/app_events.h"

#include "fsl_common.h"

static volatile uint32_t s_events;

void AppEvents_Reset(void)
{
    uint32_t irq_state = DisableGlobalIRQ();
    s_events           = 0U;
    EnableGlobalIRQ(irq_state);
}

void AppEvents_PublishFromIsr(app_event_t event)
{
    s_events |= (uint32_t)event;
}

void AppEvents_Publish(app_event_t event)
{
    uint32_t irq_state = DisableGlobalIRQ();
    s_events |= (uint32_t)event;
    EnableGlobalIRQ(irq_state);
}

uint32_t AppEvents_TakeAll(void)
{
    uint32_t events;
    uint32_t irq_state = DisableGlobalIRQ();

    events   = s_events;
    s_events = 0U;

    EnableGlobalIRQ(irq_state);
    return events;
}
