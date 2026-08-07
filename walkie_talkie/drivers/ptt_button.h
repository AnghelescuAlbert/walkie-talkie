#ifndef PTT_BUTTON_H
#define PTT_BUTTON_H

#include <stdbool.h>
#include <stdint.h>

#include "common/project_status.h"
#include "fsl_gpio.h"

typedef struct
{
    GPIO_Type *gpio;
    uint32_t pin;
    uint32_t debounce_ms;
    bool active_low;
} ptt_button_config_t;

typedef struct
{
    ptt_button_config_t config;
    uint32_t candidate_since_ms;
    bool candidate_pressed;
    bool stable_pressed;
    bool initialized;
} ptt_button_t;

project_status_t PttButton_Init(ptt_button_t *self, const ptt_button_config_t *config, uint32_t now_ms);
bool PttButton_Update(ptt_button_t *self, uint32_t now_ms);
bool PttButton_IsPressed(const ptt_button_t *self);

#endif /* PTT_BUTTON_H */
