idf_component_register(SRCS "pwm.c" "iic1602.c" "iic.c" "ui.c" "led.c" "wifi.c" "tcp.c" "main.c" "flash.c" "uart.c" "file_system.c" "web_server.c" "ota.c"
                    INCLUDE_DIRS ".")

# External file directory put here...
set(directory ../assets)

fatfs_create_rawflash_image(storage ../assets FLASH_IN_PROJECT PRESERVE_TIME)
