#include <stdio.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/gpio.h" // control de pines
#include "freertos/FreeRTOS.h" //uso de tasks, delays y temporizadores
#include "freertos/task.h" 

#include <ada_hal.h>

static const char *TAG = "example";

void __gnat_last_chance_handler(void)
{
    while (1){
        ESP_LOGI(TAG, "__gnat_last_chance_handler\n");
        continue;
    }
}

esp_err_t init_led(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = (1ULL<<1),                     /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_OUTPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_ENABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_DISABLE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);

    return ESP_OK;
}


void app_main(void)
{
    init_led();

    /* Call Ada elaboration code */
    
    Ada_Codeinit();
    
    /* ------------------------- */

    while (1)
    {
        ada_code_exec();
        vTaskDelay(1);
    }

}
