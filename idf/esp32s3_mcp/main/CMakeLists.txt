idf_component_register(SRCS "mcp_led_main.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_driver_rmt esp_driver_uart esp_driver_gpio
                                esp_event esp_netif esp_wifi lwip
                                esp_timer vfs esp_rom)
