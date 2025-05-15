#include <stdio.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h" //uso de tasks, delays y temporizadores
#include "freertos/task.h" 
#include "freertos/timers.h" 
#include "esp_log.h" // transmisión de mensajes al serial mejorada y detección de errores de ESP-IDF
#include "driver/ledc.h" // uso de pwm
#include "driver/gpio.h" // control de pines
#include "driver/adc.h" // uso de adc de la placa
#include "driver/i2c.h" // para conexión con mpu6050
#include "esp_timer.h" // para timer estilo millis()
//#include "button_gpio.h" // para librería button
//#include "iot_button.h"

#define MPU_ADDR 0X68       //declaración dirección y pines MPU6050
#define I2C_NUM I2C_NUM_0
#define PIN_LED_VERDE 10
#define PIN_LED_AMARILLO 1
#define PIN_I2C_SCL GPIO_NUM_7
#define PIN_I2C_SDA GPIO_NUM_6
#define PIN_SERVO_PWM 2  //declaración pin PWM
#define ADC_BUFFER_SIZE 10
#define PIN_BUTTON 3

int frequency = 50;         //declaración variables SERVO
int duty_cycle = 307;
// int xTimer_interval = 100;
// int timerId = 1;
// TimerHandle_t xTimer;
uint64_t t_1;
uint64_t t_2;
uint64_t t_Intr;
int interval_t_1 = 100000; // Intervalo en us para calcular media ponderada de joystick y transmitir al servo
int interval_t_Intr = 250000;
int adc_buffer[10] = {2210, 2210, 2210, 2210, 2210, 2210, 2210, 2210, 2210, 2210}; // Valor de servo horizontal
int adc_mean = 2210;
int i_adc_buffer_read = 0; // Índice de buffer de la lectura más antigua del joystick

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

states_e prior_state = NONE;
states_e current_state = STANDBY;
servo_states_e servo_state = SERVO_FULL;
gyro_states_e gyro_state = GYRO_NORMAL;

bool state_change = false;
bool button_pressed = false;

//-------------- FUNCIONES DE LED ---------------//

esp_err_t init_led(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = ((1ULL<<PIN_LED_AMARILLO) | (1ULL<<PIN_LED_VERDE)),                       /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_OUTPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_ENABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_DISABLE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);

    return ESP_OK;
}

//-------------- FUNCIONES DE BOTÓN ---------------//

void gpio_isr_handle(void *args) // Función de interrupción
{
    if ( esp_timer_get_time() >= t_Intr + interval_t_Intr ) 
    {
        t_Intr = esp_timer_get_time();
        state_change = true;
        button_pressed = true;
    }

}

esp_err_t init_button(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = (1ULL<<PIN_BUTTON),                       /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_INPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_DISABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_NEGEDGE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_BUTTON, gpio_isr_handle, NULL);
    ESP_LOGI(TAG, "Interrupt setup completed\n");
    return ESP_OK;
}

//-------------- FUNCIONES DE JOYSTICK ---------------//

esp_err_t init_adc(void)
{
    adc1_config_channel_atten(ADC1_CHANNEL_4, ADC_ATTEN_DB_12);
    adc1_config_width(ADC_WIDTH_MAX);
    return ESP_OK;
}

int read_joystick(void)
{
    //if( esp_timer_get_time() >= t_2 + interval_t_2 )            // buffer circular para ir actualizando las 10 muestras    
    //t_2 = esp_timer_get_time();
    int averaged_reading;
    int new_reading;
    int i_adc_buffer_write;

    new_reading = adc1_get_raw(ADC1_CHANNEL_4);
    //ESP_LOGI(TAG, "Current raw joystick reading: %d\n", new_reading);
    averaged_reading = adc_mean + ((new_reading - adc_buffer[i_adc_buffer_read])/ADC_BUFFER_SIZE); // algoritmo de media móvil que emplea el valor de la media de la iteración previa
    //ESP_LOGI(TAG, "Current averaged reading: %d\n", new_reading);
    i_adc_buffer_write = i_adc_buffer_read;
    
    i_adc_buffer_read++;
    if( i_adc_buffer_read >= 10 ) {
        i_adc_buffer_read = 0;
    }
    //ESP_LOGI(TAG, "Current array element to write: %d\n", i_adc_buffer_write);
    adc_buffer[i_adc_buffer_write] = new_reading;
    
    return averaged_reading;
}

//-------------- FUNCIONES DE SERVO ---------------//

esp_err_t init_pwm(void)
{
    ledc_channel_config_t channelConfig_servo = {0};
    channelConfig_servo.gpio_num = PIN_SERVO_PWM;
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
    int max_duty_cycle = 490; // correspondiente a 2 milisegundos para +90º en la práctica
    int min_duty_cycle = 110; // correspondiente a 1 milisegundos para -90º en la práctica
    int servo_bearing;
    adc_mean = read_joystick();
    duty_cycle = (int)(adc_mean * 0.09277f  + 110);
    if (duty_cycle > max_duty_cycle)
    {
        duty_cycle = max_duty_cycle;
    }
    else if (duty_cycle < min_duty_cycle)
    {
        duty_cycle = min_duty_cycle;
    }
    //ESP_LOGI(TAG, "\nCurrent pwm duty value: %d\n", duty_cycle);
    set_pwm_duty();
    servo_bearing = ((adc_mean-2210) * 90) / 4096;
    ESP_LOGI(TAG, "\nCurrent servo bearing value: %d degrees\n", servo_bearing);

    return ESP_OK;
}

//-------------- FUNCIONES DE MPU ---------------//

static esp_err_t i2c_master_init(void)
{
    int i2c_master_port = I2C_NUM;

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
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

esp_err_t init_mpu(void)
{
    uint8_t data[1];
    ESP_ERROR_CHECK(i2c_master_init());
    ESP_LOGI(TAG, "I2C initialized successfully");
    mpuReadfromReg(0x75, data, 1);
    ESP_LOGI(TAG, "%X", data[0]);
    mpuWriteReg(0x6B, 0); // MPU configuration
    mpuWriteReg(0x19, 7); // sample rate 1KHz
    mpuWriteReg(0x1C, 0);  // ACC FS Range ±2g
    mpuWriteReg(0x1B, 0);  // GYR FS Range ±250º/s

    return ESP_OK;
}

esp_err_t gyro_op (uint8_t gyro_faults)
{
    uint8_t data[14];
    mpuReadfromReg(0x3B, data, 14);
    int16_t RAWX  = (data[0]<<8)|data[1];
    int16_t RAWY  = (data[2]<<8)|data[3];
    int16_t RAWZ  = (data[4]<<8)|data[5];
    int16_t RAWT  = (data[6]<<8)|data[7];
    int16_t RAWGX = (data[8]<<8)|data[9];
    int16_t RAWGY = (data[10]<<8)|data[11];
    int16_t RAWGZ = (data[12]<<8)|data[13];
    float xg = (float)RAWX/16384;
    float yg = (float)RAWY/16384;
    float zg = (float)RAWZ/16384;
    float tg = (float)RAWT/340 + 36.53;
    float gxg = (float)RAWGX/131;
    float gyg = (float)RAWGY/131;
    float gzg = (float)RAWGZ/131;
    ESP_LOGI(TAG, "\nx=%.2f\ty=%.2f\tz=%.2f\nT=%.2f\nGx=%.2f\tGy=%.2f\tGz=%.2f\n", xg, yg, zg, tg, gxg, gyg, gzg);

    return ESP_OK;
}

// FUNCIONES DE ESTADO

esp_err_t execute_Standby_process() 
{
    // Inicializar estado nuevo
    
    if (prior_state != current_state) {
        ESP_LOGI(TAG, "Current state: %d\n", current_state);
        prior_state = current_state;
        gpio_set_level(PIN_LED_AMARILLO, 1);
    }

    // Proceso interno del estado
    vTaskDelay(1);

    // Revisar condiciones de transición
    if( state_change && button_pressed ) {
        current_state = MANUAL;
        state_change = false;
        button_pressed = false;
    }

    // Resetear estado viejo
    if (prior_state != current_state) {
        gpio_set_level(PIN_LED_AMARILLO, 0);
    }

    return ESP_OK;
}

esp_err_t execute_Manual_process() 
{
    // Inicializar estado nuevo
    
    if (prior_state != current_state) {
        ESP_LOGI(TAG, "Current state: %d\n", current_state);
        prior_state = current_state;
        gpio_set_level(PIN_LED_VERDE, 1);
    }

    // Proceso interno del estado

    if (esp_timer_get_time() >= t_1 + interval_t_1) {
        t_1 = esp_timer_get_time();
        gyro_op(0); // zero faults
        servo_op(0, 0); // zero restriction, zero redundancy
    }
    
    vTaskDelay(1);

    // Revisar condiciones de transición
    if( state_change && button_pressed ) {
        current_state = STANDBY;
        state_change = false;
        button_pressed = false;
    }

    // Resetear estado viejo
    if (prior_state != current_state)  {
        gpio_set_level(PIN_LED_VERDE, 0);
    }
    return ESP_OK;
}

esp_err_t execute_Auto_process() 
{
    return ESP_OK;
}

void app_main(void)
{
    t_1 = esp_timer_get_time();
    t_Intr = t_1;
    //-------------- LED SETUP ---------------//
    init_led();

    //-------------- BUTTON SETUP ---------------//
    init_button();

    //-------------- MPU SETUP ---------------//
    init_mpu();

    //-------------- SERVO SETUP ---------------//
    init_pwm();

    //-------------- ADC SETUP ---------------//
    init_adc();

    while(1) 
    {
        switch (current_state) 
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
            default:
                ESP_LOGE(TAG, "Default case for current state is Matched");
                break;
        }
    }
}
