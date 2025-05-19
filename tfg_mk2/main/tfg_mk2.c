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

#include <ada_hal.h>

const __uint8_t MPU_ADDR = 0x68;
const int I2C_NUM = 0;
const int PIN_LED_VERDE = 10;
const int PIN_LED_AMARILLO = 1;
const int PIN_I2C_SCL = 7;
const int PIN_I2C_SDA = 6;
const int PIN_SERVO_PWM = 2;
const int ADC_BUFFER_SIZE = 10;
const int PIN_BUTTON = 3;

int frequency = 50;         //declaración variables SERVO
int duty_cycle = 307;
// int xTimer_interval = 100;
// int timerId = 1;
// TimerHandle_t xTimer;
// uint64_t t_1;
// uint64_t t_2;
uint64_t t_Intr;
// int interval_t_1 = 100000; // Intervalo en us para calcular media ponderada de joystick y transmitir al servo
int interval_t_Intr = 250000;
int adc_buffer[10] = {2210, 2210, 2210, 2210, 2210, 2210, 2210, 2210, 2210, 2210}; // Valor de servo horizontal
int adc_mean = 2210;
int i_adc_buffer_read = 0; // Índice de buffer de la lectura más antigua del joystick

static const char* TAG = "TFG_Main";

bool state_change = false;
bool button_pressed = false;

void __gnat_last_chance_handler(void)
{
    while (1){
        ESP_LOGI(TAG, "__gnat_last_chance_handler\n");
        continue;
    }
}

void ada_esp_log(int debug_code)
{
    switch (debug_code)
    {
    case 100:
        ESP_LOGI(TAG, "Unknown state\n");
        break;
    case 101:
        ESP_LOGI(TAG, "Current state: %d\n", current_state);
        break;
    case 102:
        ESP_LOGI(TAG, "Current averaged reading: %d\n", mobile_mean);
        break;
    case 103:
        ESP_LOGI(TAG, "Current servo bearing: %d\n", servo_bearing);
        break;
    default:
        break;
    }
}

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

esp_err_t set_pwm_duty(int duty)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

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

void app_main(void)
{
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

    // Call Ada elaboration code and auxiliary Ada initialization//
    
    Ada_Codeinit();

    //ada_auxiliary_init();
    
    // ------------------------- //

    while (1)
    {
        ada_code_exec();
    }

}
