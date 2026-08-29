
# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

cmake_path(APPEND conf_file_path ${CMAKE_CURRENT_LIST_DIR} ${board} prj.conf)
set(CONF_FILE ${conf_file_path} ${CONF_FILE})
include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(walkie_talkie LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/demo_apps/led_blinky)

include(${SdkRootDirPath}/CMakeLists.txt)


include(${board}/board_files.cmake)

mcux_add_source(
    SOURCES led_blinky.c
            app/app_events.c
            app/app_events.h
            app/app_state_machine.c
            app/app_state_machine.h
            app/audio_uart_demo.c
            app/audio_uart_demo.h
            common/project_status.h
            config/board_bindings.h
            config/project_config.h
            drivers/audio_pwm.c
            drivers/audio_pwm.h
            drivers/audio_uart.c
            drivers/audio_uart.h
            drivers/microphone_adc.c
            drivers/microphone_adc.h
            drivers/nrf24l01.c
            drivers/nrf24l01.h
            drivers/ptt_button.c
            drivers/ptt_button.h
            platform/platform_init.c
            platform/platform_init.h
            platform/platform_time.c
            platform/platform_time.h
            services/audio_stream_protocol.c
            services/audio_stream_protocol.h
            services/radio_link.c
            services/radio_link.h
            services/voice_packet.c
            services/voice_packet.h
            tests/hardware/nrf24_test.c
            tests/hardware/nrf24_test.h
            tests/hardware/radio_audio_test.c
            tests/hardware/radio_audio_test.h
            tests/hardware/speaker_test.c
            tests/hardware/speaker_test.h
)

mcux_add_source(
    SOURCES led_blinky/peripherals.c
            led_blinky/peripherals.h
)
mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
mcux_add_config_mex_path( PATH ${board} )
mcux_add_include(INCLUDES led_blinky
                          .
                          app
                          common
                          config
                          drivers
                          platform
                          services)
