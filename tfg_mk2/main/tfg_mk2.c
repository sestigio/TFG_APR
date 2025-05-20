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

#define DUTY_INITIAL 307 // Para configurar PWM del Servo

const __uint8_t MPU_ADDR = 0x68;
const int I2C_NUM = 0;
const int PIN_LED_VERDE = 10;
const int PIN_LED_AMARILLO = 1;
const int PIN_LED_ROJO = 0;
const int PIN_I2C_SCL = 5;
const int PIN_I2C_SDA = 4;
const int PIN_JOYSTICK_ADC = 3;
const int PIN_SERVO_PWM = 2;
const int ADC_BUFFER_SIZE = 10;
const int PIN_BUTTON1 = 6;
const int PIN_BUTTON2 = 7;

int frequency = 50; // Para configurar PWM del Servo

uint64_t t_Intr1 = 0;
uint64_t t_Intr2 = 0;
int interval_t_Intr1 = 250000; // Para evitar los rebotes delbotón en la interrupción

bool state_change = false;
bool button1_pressed = false;
bool button2_pressed = false;

static const char* TAG = "TFG_Main";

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
        ESP_LOGE(TAG, "Unknown state\n");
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
    case 104:
        ESP_LOGI(TAG, "Current servo state: %d\n", servo_state);
        break;
    case 105:
        ESP_LOGI(TAG, "MPU has been read");
        break;
    case 106:
        ESP_LOGI(TAG, "MPU reading has been processed");
        break;
    case 107:
        ESP_LOGI(TAG, "MPU reading has been computed");
        break;
    default:
        break;
    }
}

void ada_esp_log_gyro(float x, float y, float z, float t, float gx, float gy, float gz)
{
    ESP_LOGI(TAG, "\nx=%.2f , y=%.2f , z=%.2f\nT=%.2f\nGx=%.2f , Gy=%.2f , Gz=%.2f\n", x, y, z, t, gx, gy, gz);
}

//-------------- FUNCIONES DE LED ---------------//

esp_err_t init_led(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = ((1ULL<<PIN_LED_ROJO) | (1ULL<<PIN_LED_AMARILLO) | (1ULL<<PIN_LED_VERDE)),                       /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_OUTPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_ENABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_DISABLE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);

    return ESP_OK;
}

//-------------- FUNCIONES DE BOTÓN ---------------//

void button1_isr_handle(void *args) // Función de interrupción de botón 1
{
    if ( esp_timer_get_time() >= t_Intr1 + interval_t_Intr1 ) 
    {
        t_Intr1 = esp_timer_get_time();
        state_change = true;
        button1_pressed = true;
    }
}

void button2_isr_handle(void *args) // Función de interrupción de botón 2
{
    if ( esp_timer_get_time() >= t_Intr2 + interval_t_Intr1 ) 
    {
        t_Intr2 = esp_timer_get_time();
        button2_pressed = true;
    }
}

esp_err_t init_buttons(void)
{
    gpio_config_t pGPIOConfig =
    {
        .pin_bit_mask = ((1ULL<<PIN_BUTTON1) | (1ULL<<PIN_BUTTON2)),                       /*!< GPIO pin: set with bit mask, each bit maps to a GPIO */
        .mode = GPIO_MODE_INPUT,               /*!< GPIO mode: set input/output mode                     */
        .pull_up_en = GPIO_PULLUP_DISABLE,           /*!< GPIO pull-up                                         */
        .pull_down_en = GPIO_PULLDOWN_DISABLE, /*!< GPIO pull-down                                       */
        .intr_type = GPIO_INTR_NEGEDGE,         /*!< GPIO interrupt type                                  */
    };

    gpio_config(&pGPIOConfig);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_BUTTON1, button1_isr_handle, NULL);
    gpio_isr_handler_add(PIN_BUTTON2, button2_isr_handle, NULL);
    ESP_LOGI(TAG, "Interrupt setup completed\n");
    return ESP_OK;
}

//-------------- FUNCIONES DE JOYSTICK ---------------//

esp_err_t init_adc(void)
{
    adc1_config_channel_atten(PIN_JOYSTICK_ADC, ADC_ATTEN_DB_12);
    adc1_config_width(ADC_WIDTH_MAX);
    return ESP_OK;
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
    channelConfig_servo.duty = DUTY_INITIAL;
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
    init_buttons();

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
