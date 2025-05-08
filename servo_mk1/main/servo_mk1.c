#include <stdio.h>
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_log.h"
#include "esp_timer.h"

#define pin_pwm 0

int frequency = 50;
bool direccion = 0;
int duty_cycle = 307;
int xTimer_interval = 100;
int interval = 100000;
int timerId = 1;
TimerHandle_t xTimer;
static const char* TAG = "Main";
int64_t t1;



esp_err_t set_pwm(void);
//esp_err_t set_timer(void);
esp_err_t set_pwm_duty(void);


/*void vTimerCallback(TimerHandle_t pxTimer)
{
    ESP_LOGI(TAG, "Event was called from FreeRTOS timer");
}*/

esp_err_t mod_servo(void)
{
    int max_duty_cycle = 490; // correspondiente a 2 milisegundos para +90º en teoría
    int min_duty_cycle = 110; // correspondiente a 1 milisegundos para -90º en teoría
    if (esp_timer_get_time() >= t1 + interval)
    {
        t1 = esp_timer_get_time();
        ESP_LOGI(TAG, "Event was called from esp timer");
        
        if (!direccion) 
        {
            duty_cycle+=10;
            if (duty_cycle >= max_duty_cycle) 
            {
                direccion=!direccion;
            }
        }
        if (direccion) 
        {
            duty_cycle-=10;
            if (duty_cycle <= min_duty_cycle) 
            {
                direccion=!direccion;
            }
        }
        set_pwm_duty();
    }
    return ESP_OK;
}

void app_main(void)
{
    t1=esp_timer_get_time();
    set_pwm();
    //set_timer();
    while(1) {
        mod_servo();
        vTaskDelay(1);
    }
}

/*esp_err_t set_timer(void)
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
    */

esp_err_t set_pwm(void)
{
    ledc_channel_config_t channelConfig_servo = {0};
    channelConfig_servo.gpio_num = pin_pwm;
    channelConfig_servo.speed_mode = LEDC_LOW_SPEED_MODE;
    channelConfig_servo.channel = LEDC_CHANNEL_0;
    channelConfig_servo.intr_type = LEDC_INTR_DISABLE;
    channelConfig_servo.timer_sel = LEDC_TIMER_0;
    channelConfig_servo.duty = duty_cycle;
    ledc_channel_config(&channelConfig_servo);

    ledc_timer_config_t timerConfig_servo = {0};
    timerConfig_servo.speed_mode = LEDC_LOW_SPEED_MODE;
    timerConfig_servo.duty_resolution = LEDC_TIMER_12_BIT;
    timerConfig_servo.timer_num = LEDC_TIMER_0;
    timerConfig_servo.freq_hz = frequency;
    ledc_timer_config(&timerConfig_servo);

    return ESP_OK;
}

esp_err_t set_pwm_duty(void)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty_cycle);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

    return ESP_OK;
}
