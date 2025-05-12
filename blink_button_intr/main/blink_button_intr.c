#include <stdio.h>
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

#define BOTON 3
#define LEDVERDE GPIO_NUM_10
#define LEDAMARILLO GPIO_NUM_1
#define LEDROJO GPIO_NUM_0
#define GPIO_OUTPUT_PIN_SEL  ((1ULL<<GPIO_NUM_10) | (1ULL<<GPIO_NUM_0) | (1ULL<<GPIO_NUM_1))

static const char* TAG = "blinkyButtonIntr";
bool led1 = 0;
int estado = 0;
int estado_previo = 0;
int led_activo;
uint64_t t1;
uint64_t t_intr;
int interval_t_intr = 150000;
int interval_t1 = 500000;

void gpio_isr_handle(void *args)
{
    if ( esp_timer_get_time() >= t_intr + interval_t_intr ) 
    {
        estado++;
        t_intr = esp_timer_get_time();
    }
    if (estado >= 4) 
    {
        estado = 0;
    }
}

esp_err_t gpio_led_setup(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = GPIO_OUTPUT_PIN_SEL,                       /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_OUTPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_ENABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_DISABLE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);
    ESP_LOGI(TAG, "GPIO setup completed\n");
    return ESP_OK;
}

esp_err_t intr_setup(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = (1ULL<<GPIO_NUM_3),                       /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_INPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_DISABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_NEGEDGE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BOTON, gpio_isr_handle, NULL);
    ESP_LOGI(TAG, "Interrupt setup completed\n");
    return ESP_OK;
}

void app_main(void)
{
    intr_setup();
    gpio_led_setup();

    t1 = esp_timer_get_time();
    t_intr = esp_timer_get_time();
    ESP_LOGI(TAG, "Setup finished");
    while (1)
    {
        if( estado_previo != estado)
        {
            estado_previo = estado;
            ESP_LOGI(TAG, "Interrupt called: estado %d\n", estado);
        }

        if (estado == 0)
        {
            led_activo = LEDVERDE;
            gpio_set_level(LEDAMARILLO, 0);
            gpio_set_level(LEDROJO, 0);
        }
        else if (estado == 1)
        {
            led_activo = LEDAMARILLO;
            gpio_set_level(LEDVERDE, 0);
            gpio_set_level(LEDROJO, 0);
        }
        else if (estado == 2)
        {
            led_activo = LEDROJO;
            gpio_set_level(LEDVERDE, 0);
            gpio_set_level(LEDAMARILLO, 0);
        }

        if (esp_timer_get_time() >= t1 + interval_t1) 
            {
                t1 = esp_timer_get_time();
                led1 = !led1;
                vTaskDelay(1);
            }
        
        gpio_set_level(led_activo, led1);
        
    }
}
