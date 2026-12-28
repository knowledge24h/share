#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_log.h"

static const char *TAG = "hello_s3";

void app_main(void)
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    ESP_LOGI(TAG, "Hello world! Target=%s, cores=%d", CONFIG_IDF_TARGET, chip_info.cores);

    int count = 0;
    while (1) {
        ESP_LOGI(TAG, "tick %d", count++);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
