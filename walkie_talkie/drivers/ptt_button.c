#include "drivers/ptt_button.h"

#include <stddef.h>

static bool PttButton_ReadRaw(const ptt_button_t *self)
{
    bool high = GPIO_PinRead(self->config.gpio, self->config.pin) != 0U;
    return self->config.active_low ? !high : high;
}

project_status_t PttButton_Init(ptt_button_t *self, const ptt_button_config_t *config, uint32_t now_ms)
{
    if ((self == NULL) || (config == NULL) || (config->gpio == NULL))
    {
        return kProjectStatus_InvalidArgument;
    }

    self->config             = *config;
    self->candidate_pressed  = PttButton_ReadRaw(self);
    self->stable_pressed     = self->candidate_pressed;
    self->candidate_since_ms = now_ms;
    self->initialized        = true;
    return kProjectStatus_Ok;
}

bool PttButton_Update(ptt_button_t *self, uint32_t now_ms)
{
    bool raw_pressed;

    if ((self == NULL) || !self->initialized)
    {
        return false;
    }

    raw_pressed = PttButton_ReadRaw(self);
    if (raw_pressed != self->candidate_pressed)
    {
        self->candidate_pressed  = raw_pressed;
        self->candidate_since_ms = now_ms;
        return false;
    }

    if ((self->stable_pressed != self->candidate_pressed) &&
        ((uint32_t)(now_ms - self->candidate_since_ms) >= self->config.debounce_ms))
    {
        self->stable_pressed = self->candidate_pressed;
        return true;
    }

    return false;
}

bool PttButton_IsPressed(const ptt_button_t *self)
{
    return (self != NULL) && self->initialized && self->stable_pressed;
}
