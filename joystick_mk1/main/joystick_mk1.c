#include <stdio.h>
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_log.h"

#define pin_pwm 0

int adc_val = 0;
int xTimer_interval = 300;
int timerId = 1;
TimerHandle_t xTimer;
static const char* TAG = "Main";

esp_err_t set_timer(void);
esp_err_t set_adc(void);


void vTimerCallback(TimerHandle_t pxTimer)
{
    ESP_LOGI(TAG, "Event was called from timer");
    adc_val = adc1_get_raw(ADC1_CHANNEL_4);
    ESP_LOGI(TAG, "Current ADC value: %d ", adc_val);
}

void app_main(void)
{
    set_timer();
    set_adc();
}

esp_err_t set_timer(void)
{
    ESP_LOGI(TAG, "Setting timer");
    xTimer = xTimerCreate(
        "Timer",                            // Just a text name, not used by the kernel.
        pdMS_TO_TICKS(xTimer_interval), // The timer period in ticks.
        pdTRUE,                             // The timers will auto-reload themselves when they expire.
        (void *)timerId,                          // Assign each timer a unique id equal to its array index.
        vTimerCallback                      // Each timer calls the same callback when it expires.
    );
    if (xTimer == NULL) 
    { 
        // The timer was not created.
        ESP_LOGE(TAG, "The timer was not created");
    }
    else
    {
        // Start the timer.  No block time is specified, and even if one was
        // it would be ignored because the scheduler has not yet been
            // started.
        if (xTimerStart(xTimer, 0) != pdPASS)
        {
            // The timer could not be set into the Active state.
            ESP_LOGE(TAG, "The timer could not be set into the Active state");
        }
    }

    return ESP_OK;
}

esp_err_t set_adc(void)
{
    adc1_config_channel_atten(ADC1_CHANNEL_4, ADC_ATTEN_DB_12);
    adc1_config_width(ADC_WIDTH_MAX);
    return ESP_OK;
}

