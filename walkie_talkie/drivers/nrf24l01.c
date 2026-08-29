#include "drivers/nrf24l01.h"
#include <string.h>

static void Nrf24_Select(nrf24_t *self)
{
    GPIO_PinWrite(self->config.csn_gpio, self->config.csn_pin, 0U);
}

static void Nrf24_Deselect(nrf24_t *self)
{
    GPIO_PinWrite(self->config.csn_gpio, self->config.csn_pin, 1U);
}

static uint8_t Nrf24_SpiTransfer(nrf24_t *self, uint8_t byte)
{
    uint8_t rx_byte = 0;
    lpspi_transfer_t transfer;
    transfer.txData = &byte;
    transfer.rxData = &rx_byte;
    transfer.dataSize = 1;
    transfer.configFlags = kLPSPI_MasterPcsContinuous;
    
    (void)LPSPI_MasterTransferBlocking(self->config.spi_base, &transfer);
    return rx_byte;
}

void Nrf24_CeHigh(nrf24_t *self)
{
    GPIO_PinWrite(self->config.ce_gpio, self->config.ce_pin, 1U);
}

void Nrf24_CeLow(nrf24_t *self)
{
    GPIO_PinWrite(self->config.ce_gpio, self->config.ce_pin, 0U);
}

project_status_t Nrf24_Init(nrf24_t *self, const nrf24_config_t *config)
{
    if ((self == NULL) || (config == NULL) || (config->spi_base == NULL) || 
        (config->ce_gpio == NULL) || (config->csn_gpio == NULL))
    {
        return kProjectStatus_InvalidArgument;
    }

    memset(self, 0, sizeof(*self));
    self->config = *config;

    // CSN high, CE low initially
    Nrf24_Deselect(self);
    Nrf24_CeLow(self);

    // Give the chip ~100ms to boot up fully after power-on
    // (Note: Caller should handle any board boot delays, but we do basic setup here)

    // Basic register setup:
    // Set payload width for pipe 0
    Nrf24_WriteRegByte(self, NRF24_REG_RX_PW_P0, self->config.payload_size);
    
    // Set channel
    Nrf24_SetChannel(self, self->config.channel);

    // Set Data Rate and Power Level
    uint8_t rf_setup = 0x06U; // default 1Mbps, 0dBm (0x06)
    if (self->config.datarate == kNrf24DataRate_2Mbps)
    {
        rf_setup = 0x0EU; // 2Mbps, 0dBm
    }
    else if (self->config.datarate == kNrf24DataRate_250kbps)
    {
        rf_setup = 0x26U; // 250kbps, 0dBm
    }
    
    // Set output power level
    rf_setup &= ~0x06U; // clear PWR bits
    rf_setup |= (uint8_t)(self->config.power << 1U);
    Nrf24_WriteRegByte(self, NRF24_REG_RF_SETUP, rf_setup);

    // Disable Auto-ACK on all pipes for real-time audio broadcasting (like UDP)
    Nrf24_WriteRegByte(self, NRF24_REG_EN_AA, 0x00U); 
    Nrf24_WriteRegByte(self, NRF24_REG_EN_RXADDR, 0x01U); // Enable RX address pipe 0
    
    // Disable retransmissions
    Nrf24_WriteRegByte(self, NRF24_REG_SETUP_RETR, 0x00U);

    // Enable dynamic payload length (optional, but keep it fixed size for stability)
    Nrf24_WriteRegByte(self, NRF24_REG_DYNPD, 0x00U);

    self->initialized = true;
    return kProjectStatus_Ok;
}

project_status_t Nrf24_SetChannel(nrf24_t *self, uint8_t channel)
{
    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }
    // nRF24 channel must be 0 to 125
    if (channel > 125U)
    {
        channel = 125U;
    }
    Nrf24_WriteRegByte(self, NRF24_REG_RF_CH, channel);
    return kProjectStatus_Ok;
}

project_status_t Nrf24_SetRxMode(nrf24_t *self)
{
    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }
    
    Nrf24_CeLow(self);
    // Config: Enable CRC, 2-byte CRC, PWR_UP, PRIM_RX
    uint8_t config = 0x0FU; 
    Nrf24_WriteRegByte(self, NRF24_REG_CONFIG, config);
    
    // Clear status register flags
    Nrf24_ClearInterrupts(self, NRF24_FLAG_RX_DR | NRF24_FLAG_TX_DS | NRF24_FLAG_MAX_RT);
    
    // Flush FIFOs
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_FLUSH_RX);
    Nrf24_Deselect(self);
    
    Nrf24_CeHigh(self);
    return kProjectStatus_Ok;
}

project_status_t Nrf24_SetTxMode(nrf24_t *self)
{
    if ((self == NULL) || !self->initialized)
    {
        return kProjectStatus_NotInitialized;
    }

    Nrf24_CeLow(self);
    // Config: Enable CRC, 2-byte CRC, PWR_UP, PRIM_TX
    uint8_t config = 0x0EU;
    Nrf24_WriteRegByte(self, NRF24_REG_CONFIG, config);

    // Clear status flags
    Nrf24_ClearInterrupts(self, NRF24_FLAG_RX_DR | NRF24_FLAG_TX_DS | NRF24_FLAG_MAX_RT);

    // Flush FIFOs
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_FLUSH_TX);
    Nrf24_Deselect(self);

    return kProjectStatus_Ok;
}

project_status_t Nrf24_WriteRegister(nrf24_t *self, uint8_t reg, const uint8_t *data, size_t size)
{
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_W_REGISTER | reg);
    for (size_t i = 0; i < size; i++)
    {
        Nrf24_SpiTransfer(self, data[i]);
    }
    Nrf24_Deselect(self);
    return kProjectStatus_Ok;
}

project_status_t Nrf24_ReadRegister(nrf24_t *self, uint8_t reg, uint8_t *data, size_t size)
{
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_R_REGISTER | reg);
    for (size_t i = 0; i < size; i++)
    {
        data[i] = Nrf24_SpiTransfer(self, NRF24_CMD_NOP);
    }
    Nrf24_Deselect(self);
    return kProjectStatus_Ok;
}

project_status_t Nrf24_WriteRegByte(nrf24_t *self, uint8_t reg, uint8_t value)
{
    return Nrf24_WriteRegister(self, reg, &value, 1);
}

uint8_t Nrf24_ReadRegByte(nrf24_t *self, uint8_t reg)
{
    uint8_t value = 0;
    (void)Nrf24_ReadRegister(self, reg, &value, 1);
    return value;
}

project_status_t Nrf24_WritePayload(nrf24_t *self, const uint8_t *data, size_t size)
{
    if (size > 32)
    {
        size = 32;
    }
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_W_TX_PAYLOAD);
    for (size_t i = 0; i < size; i++)
    {
        Nrf24_SpiTransfer(self, data[i]);
    }
    Nrf24_Deselect(self);
    
    // Toggle CE high for at least 10us to trigger TX transmission
    Nrf24_CeHigh(self);
    // Simple delay (roughly 15us at 12M/48M core)
    for (volatile uint32_t i = 0; i < 200; i++) {}
    Nrf24_CeLow(self);
    
    return kProjectStatus_Ok;
}

project_status_t Nrf24_ReadPayload(nrf24_t *self, uint8_t *data, size_t size)
{
    if (size > 32)
    {
        size = 32;
    }
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_R_RX_PAYLOAD);
    for (size_t i = 0; i < size; i++)
    {
        data[i] = Nrf24_SpiTransfer(self, NRF24_CMD_NOP);
    }
    Nrf24_Deselect(self);
    return kProjectStatus_Ok;
}

project_status_t Nrf24_FlushTx(nrf24_t *self)
{
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_FLUSH_TX);
    Nrf24_Deselect(self);
    return kProjectStatus_Ok;
}

project_status_t Nrf24_FlushRx(nrf24_t *self)
{
    Nrf24_Select(self);
    Nrf24_SpiTransfer(self, NRF24_CMD_FLUSH_RX);
    Nrf24_Deselect(self);
    return kProjectStatus_Ok;
}

project_status_t Nrf24_ClearInterrupts(nrf24_t *self, uint8_t flags)
{
    // Write 1 to clear status bits in STATUS register
    return Nrf24_WriteRegByte(self, NRF24_REG_STATUS, flags);
}

uint8_t Nrf24_GetStatus(nrf24_t *self)
{
    Nrf24_Select(self);
    uint8_t status = Nrf24_SpiTransfer(self, NRF24_CMD_NOP);
    Nrf24_Deselect(self);
    return status;
}

bool Nrf24_IsDataReady(nrf24_t *self)
{
    return (Nrf24_GetStatus(self) & NRF24_FLAG_RX_DR) != 0U;
}

bool Nrf24_IsTxDone(nrf24_t *self)
{
    return (Nrf24_GetStatus(self) & NRF24_FLAG_TX_DS) != 0U;
}

bool Nrf24_IsMaxRt(nrf24_t *self)
{
    return (Nrf24_GetStatus(self) & NRF24_FLAG_MAX_RT) != 0U;
}
