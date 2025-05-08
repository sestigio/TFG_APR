#include <stdio.h>
#include "freertos/FreeRTOS.h" //uso de tasks, delays y temporizadores
#include "freertos/task.h" 
#include "freertos/timers.h" 
#include "esp_log.h" // transmisión de mensajes al serial mejorada y detección de errores de ESP-IDF
#include "driver/ledc.h" // uso de pwm
#include "driver/gpio.h" // control de pines
#include "driver/adc.h" // uso de adc de la placa
#include "driver/i2c.h" // para conexión con mpu6050
#include "esp_timer.h" // para timer estilo millis()
#include "button_gpio.h" // para librería button
#include "iot_button.h"

#define MPU_ADDR 0X68       //declaración dirección y pines MPU6050
#define I2C_NUM I2C_NUM_0
#define I2C_SCL GPIO_NUM_7
#define I2C_SDA GPIO_NUM_6
#define pin_pwm GPIO_NUM_0  //declaración pin PWM

int frequency = 50;         //declaración variables SERVO
bool direccion = 0;
int duty_cycle = 307;
int xTimer_interval = 100;
int timerId = 1;
TimerHandle_t xTimer;

static const char* TAG = "TFG_Main";

typedef enum {
    NONE,           // ningún estado, valor empleado por prior_state en el setup
    STANDBY,        // inicio del sistema, sin salidas activas, a la espera de activación por botón
    MANUAL, // sistema con operación manual mediante joystick
    AUTO,   // sistema con operación automática para mantener avión horizontal
} states_e;

typedef enum {
    SERVO_FULL,
    SERVO_RESTRICTED,
    SERVO_REDUNDANT,
} servo_states_e;

typedef enum {
    GYRO_NORMAL,
    GYRO_REDUNDANT,
} gyro_states_e;

states_e prior_state, state;
servo_states_e servo_state = SERVO_FULL;
gyro_states_e gyro_state = GYRO_NORMAL;

prior_state = NONE;
state = STANDBY;

//u_int64_t esp_timer_get_time();

//-------------- FUNCIONES DE BOTÓN ---------------//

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
        .disable_pull = 0,
    };
    iot_button_new_gpio_device(&btn_cfg, &gpio_btn_cfg, &ret_button);

    return ESP_OK;
}

//-------------- FUNCIONES DE SERVO ---------------//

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

esp_err_t servo_op (bool restriction, bool redundancy)
{

}

//-------------- FUNCIONES DE MPU ---------------//

static esp_err_t i2c_master_init(void)
{
    int i2c_master_port = I2C_NUM;

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_SDA,
        .scl_io_num = I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 200000,
    };
    i2c_param_config(i2c_master_port, &conf);
    return i2c_driver_install(i2c_master_port, conf.mode, 0, 0, 0);
}

esp_err_t mpuReadfromReg (uint8_t Reg, uint8_t *ReadBuffer, size_t len)
{
	return (i2c_master_write_read_device(I2C_NUM, MPU_ADDR, &Reg, 1, ReadBuffer, len, 2000));
}

esp_err_t mpuWriteReg (uint8_t Reg, uint8_t data)
{
	uint8_t writeBuf[2];  // writeBuf[len+1];
	writeBuf[0] = Reg;
	writeBuf[1] = data;
	return (i2c_master_write_to_device(I2C_NUM, MPU_ADDR, writeBuf, 2, 1000));
}

esp_err_t gyro_op (uint8_t gyro_faults)
{
    
}

// FUNCIONES DE ESTADO

esp_err_t execute_Standby_process() 
{
    // Inicializar estado nuevo
    if (prior_state != state)
    {
        prior_state = state;
    }

    // Proceso interno del estado
    vTaskDelay(1);

    // Revisar condiciones de transición
    if( iot_button_get_event(button_handle) == BUTTON_PRESS_END )
    {
        state = MANUAL;
    }

    // Resetear estado viejo
    if (prior_state != state) 
    {
        
    }

    return ESP_OK;
}

esp_err_t execute_Manual_process() 
{
    return ESP_OK;
}

esp_err_t execute_Auto_process() 
{
    return ESP_OK;
}

esp_err_t execute_FaultySystem_process() 
{
    return ESP_OK;
}

void app_main(void)
{
    //-------------- MPU SETUP ---------------//
    ESP_ERROR_CHECK(i2c_master_init());
    ESP_LOGI(TAG, "I2C initialized successfully");
    mpuReadfromReg(0x75, data, 1);
    ESP_LOGI(TAG, "%X", data[0]);
    mpuWriteReg(0x6B, 0); // MPU configuration
    mpuWriteReg(0x19, 7); // sample rate 1KHz
    mpuWriteReg(0x1C, 0);  // ACC FS Range ±2g
    mpuWriteReg(0x1B, 0);  // GYR FS Range ±250º/s

    //-------------- SERVO SETUP ---------------//
    set_pwm();

    //-------------- ADC SETUP ---------------//
    set_adc();


    while(1) 
    {
        switch state 
        {
            case STANDBY:
                execute_Standby_process();
                break;
            case MANUAL:
                execute_Manual_process();
                break;
            case AUTO:
                execute_Auto_process();
                break;
            case FAULTY_SYSTEM:
                execute_FaultySystem_process();
                break;
        }
    }
}
