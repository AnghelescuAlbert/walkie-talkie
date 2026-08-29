#ifndef NRF24L01_H
#define NRF24L01_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "common/project_status.h"
#include "fsl_lpspi.h"
#include "fsl_gpio.h"

// nRF24L01 Register Map
#define NRF24_REG_CONFIG      0x00U
#define NRF24_REG_EN_AA       0x01U
#define NRF24_REG_EN_RXADDR   0x02U
#define NRF24_REG_SETUP_AW    0x03U
#define NRF24_REG_SETUP_RETR  0x04U
#define NRF24_REG_RF_CH       0x05U
#define NRF24_REG_RF_SETUP    0x06U
#define NRF24_REG_STATUS      0x07U
#define NRF24_REG_OBSERVE_TX  0x08U
#define NRF24_REG_RPD         0x09U
#define NRF24_REG_RX_ADDR_P0  0x0AU
#define NRF24_REG_RX_ADDR_P1  0x0BU
#define NRF24_REG_RX_ADDR_P2  0x0CU
#define NRF24_REG_RX_ADDR_P3  0x0DU
#define NRF24_REG_RX_ADDR_P4  0x0EU
#define NRF24_REG_RX_ADDR_P5  0x0FU
#define NRF24_REG_TX_ADDR     0x10U
#define NRF24_REG_RX_PW_P0    0x11U
#define NRF24_REG_RX_PW_P1    0x12U
#define NRF24_REG_RX_PW_P2    0x13U
#define NRF24_REG_RX_PW_P3    0x14U
#define NRF24_REG_RX_PW_P4    0x15U
#define NRF24_REG_RX_PW_P5    0x16U
#define NRF24_REG_FIFO_STATUS 0x17U
#define NRF24_REG_DYNPD       0x1CU
#define NRF24_REG_FEATURE     0x1DU

// nRF24L01 SPI Commands
#define NRF24_CMD_R_REGISTER         0x00U
#define NRF24_CMD_W_REGISTER         0x20U
#define NRF24_CMD_R_RX_PAYLOAD       0x61U
#define NRF24_CMD_W_TX_PAYLOAD       0xA0U
#define NRF24_CMD_FLUSH_TX           0xE1U
#define NRF24_CMD_FLUSH_RX           0xE2U
#define NRF24_CMD_REUSE_TX_PL        0xE3U
#define NRF24_CMD_R_RX_PL_WID        0x60U
#define NRF24_CMD_W_ACK_PAYLOAD      0xA8U
#define NRF24_CMD_W_TX_PAYLOAD_NOACK 0xB0U
#define NRF24_CMD_NOP                0xFFU

// nRF24L01 Status Flags
#define NRF24_FLAG_RX_DR  0x40U // Data Ready RX FIFO interrupt flag
#define NRF24_FLAG_TX_DS  0x20U // Data Sent TX FIFO interrupt flag
#define NRF24_FLAG_MAX_RT 0x10U // Maximum number of TX retransmits interrupt flag

// Configurable settings
typedef enum
{
    kNrf24DataRate_1Mbps = 0U,
    kNrf24DataRate_2Mbps = 1U,
    kNrf24DataRate_250kbps = 2U
} nrf24_datarate_t;

typedef enum
{
    kNrf24Db_Min18 = 0U,
    kNrf24Db_Min12 = 1U,
    kNrf24Db_Min6  = 2U,
    kNrf24Db_0     = 3U
} nrf24_power_t;

typedef struct
{
    LPSPI_Type *spi_base;
    GPIO_Type  *ce_gpio;
    uint32_t    ce_pin;
    GPIO_Type  *csn_gpio;
    uint32_t    csn_pin;
    GPIO_Type  *irq_gpio;
    uint32_t    irq_pin;
    
    uint8_t     channel;
    nrf24_datarate_t datarate;
    nrf24_power_t   power;
    uint8_t     payload_size; // Max 32 bytes
} nrf24_config_t;

typedef struct
{
    nrf24_config_t config;
    bool initialized;
} nrf24_t;

project_status_t Nrf24_Init(nrf24_t *self, const nrf24_config_t *config);
project_status_t Nrf24_SetChannel(nrf24_t *self, uint8_t channel);
project_status_t Nrf24_SetRxMode(nrf24_t *self);
project_status_t Nrf24_SetTxMode(nrf24_t *self);

project_status_t Nrf24_WriteRegister(nrf24_t *self, uint8_t reg, const uint8_t *data, size_t size);
project_status_t Nrf24_ReadRegister(nrf24_t *self, uint8_t reg, uint8_t *data, size_t size);
project_status_t Nrf24_WriteRegByte(nrf24_t *self, uint8_t reg, uint8_t value);
uint8_t          Nrf24_ReadRegByte(nrf24_t *self, uint8_t reg);

project_status_t Nrf24_WritePayload(nrf24_t *self, const uint8_t *data, size_t size);
project_status_t Nrf24_ReadPayload(nrf24_t *self, uint8_t *data, size_t size);
project_status_t Nrf24_FlushTx(nrf24_t *self);
project_status_t Nrf24_FlushRx(nrf24_t *self);

project_status_t Nrf24_ClearInterrupts(nrf24_t *self, uint8_t flags);
uint8_t          Nrf24_GetStatus(nrf24_t *self);
bool             Nrf24_IsDataReady(nrf24_t *self);
bool             Nrf24_IsTxDone(nrf24_t *self);
bool             Nrf24_IsMaxRt(nrf24_t *self);

void Nrf24_CeHigh(nrf24_t *self);
void Nrf24_CeLow(nrf24_t *self);

#endif // NRF24L01_H
