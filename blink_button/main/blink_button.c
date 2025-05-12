#include <stdio.h>
#include "button_gpio.h" // para librería button
#include "iot_button.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

#define PINBOTON GPIO_NUM_2
#define PINVERDE GPIO_NUM_3

#define GPIO_INPUT_PIN_SEL  ((1ULL<<GPIO_INPUT_IO_0) | (1ULL<<GPIO_INPUT_IO_1))

button_handle_t ret_button;

uint64_t t1;
uint64_t interval_t1 = 500000;
bool estado = 0;
bool led1 = 0;
static const char* TAG = "blinkyButton";

esp_err_t gpio_setup(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = GPIO_NUM_2,                       /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_INPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_DISABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_DISABLE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);
    gpio_reset_pin(GPIO_NUM_3);
    gpio_set_direction(GPIO_NUM_3,GPIO_MODE_OUTPUT);
    return ESP_OK;
}

esp_err_t button_setup(void)
{
    button_config_t btn_cfg = {
        .long_press_time = CONFIG_BUTTON_LONG_PRESS_TIME_MS,
        .short_press_time = CONFIG_BUTTON_SHORT_PRESS_TIME_MS,
    };
    button_gpio_config_t gpio_btn_cfg = {
        .gpio_num = GPIO_NUM_2,
        .active_level = 0,
        .enable_power_save = 0,
        .disable_pull = 1,
    };
    iot_button_new_gpio_device(&btn_cfg, &gpio_btn_cfg, &ret_button);

    return ESP_OK;
}

// esp_err_t gpio_config(const gpio_config_t *pGPIOConfig);
// esp_err_t gpio_set_level(gpio_num_t gpio_num, uint32_t level);

void app_main(void)
{
    gpio_setup();
    button_setup();
    t1 = esp_timer_get_time();
    ESP_LOGI(TAG, "Setup finished");
    while (1)
    {
        if (iot_button_get_event(ret_button) == BUTTON_PRESS_END)
        {
            estado = !estado;
            ESP_LOGI(TAG, "Button pressed");
        }

        if (estado)
        {
            interval_t1 = 1000000;
        }
        else 
        {
            interval_t1 = 500000;
        }

        if (esp_timer_get_time() >= t1 + interval_t1) 
            {
                t1 = esp_timer_get_time();
                led1 = !led1;
                vTaskDelay(1);
            }
        gpio_set_level(PINVERDE, led1);
        
    }
}
