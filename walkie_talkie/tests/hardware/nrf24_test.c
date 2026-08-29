#include "tests/hardware/nrf24_test.h"
#include "drivers/nrf24l01.h"
#include "platform/platform_init.h"
#include "config/board_bindings.h"
#include "fsl_debug_console.h"

project_status_t Nrf24Test_Run(void)
{
    PRINTF("--- nRF24L01+ Hardware Verification Test ---\r\n");

    PRINTF("[TEST] Calling Platform_InitRadioRouting()...\r\n");
    project_status_t status = Platform_InitRadioRouting();
    if (status != kProjectStatus_Ok)
    {
        PRINTF("[TEST] Failed to initialize radio platform routing.\r\n");
        return status;
    }
    PRINTF("[TEST] Platform_InitRadioRouting() complete.\r\n");

    nrf24_config_t config = {
        .spi_base = BOARD_NRF24_SPI,
        .ce_gpio = BOARD_NRF24_CE_GPIO,
        .ce_pin = BOARD_NRF24_CE_PIN,
        .csn_gpio = GPIO2, // P2_6 is GPIO2 pin 6
        .csn_pin = 6U,
        .irq_gpio = BOARD_NRF24_IRQ_GPIO,
        .irq_pin = BOARD_NRF24_IRQ_PIN,
        .channel = 40U,
        .datarate = kNrf24DataRate_2Mbps,
        .power = kNrf24Db_0,
        .payload_size = 32U
    };

    // Need to init CSN as GPIO since we are driving it manually in the nRF24 driver
    gpio_pin_config_t csnConfig = {
        .pinDirection = kGPIO_DigitalOutput,
        .outputLogic = 1U
    };
    PRINTF("[TEST] Initializing CSN GPIO...\r\n");
    GPIO_PinInit(config.csn_gpio, config.csn_pin, &csnConfig);
    PRINTF("[TEST] CSN GPIO initialized.\r\n");

    nrf24_t radio;
    PRINTF("[TEST] Calling Nrf24_Init()...\r\n");
    status = Nrf24_Init(&radio, &config);
    if (status != kProjectStatus_Ok)
    {
        PRINTF("[TEST] Nrf24_Init failed with status %d\r\n", status);
        return status;
    }
    PRINTF("[TEST] Nrf24_Init() complete.\r\n");

    // Give it a small delay
    for (volatile uint32_t i = 0; i < 1000000; i++) {}

    // Read the CONFIG register (default power up value is usually 0x08, or whatever we set in Init)
    // Nrf24_Init sets it to some value? Actually Nrf24_Init doesn't set CONFIG, SetRxMode/SetTxMode does.
    // Let's read CONFIG anyway.
    uint8_t config_val = Nrf24_ReadRegByte(&radio, NRF24_REG_CONFIG);
    PRINTF("[TEST] CONFIG Register: 0x%02X\r\n", config_val);

    // Read RF_SETUP which Nrf24_Init sets to 0x0E (2Mbps, 0dBm)
    uint8_t rf_setup = Nrf24_ReadRegByte(&radio, NRF24_REG_RF_SETUP);
    PRINTF("[TEST] RF_SETUP Register (Expected 0x0E): 0x%02X\r\n", rf_setup);

    if (rf_setup == 0x0E)
    {
        PRINTF("[TEST] SUCCESS: SPI communication with nRF24L01+ verified.\r\n");
    }
    else
    {
        PRINTF("[TEST] FAIL: Unexpected register value. Check wiring or SPI config.\r\n");
        return kProjectStatus_HardwareError;
    }

    return kProjectStatus_Ok;
}
