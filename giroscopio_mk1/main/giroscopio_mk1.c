/* i2c - Simple Example

   Simple I2C example that shows how to initialize I2C
   as well as reading and writing from and to registers for a sensor connected over I2C.

   The sensor used in this example is a MPU9250 inertial measurement unit.
*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/i2c.h"

static const char *TAG = "example";

#define MPU_ADDR 0X68
#define I2C_NUM I2C_NUM_0
#define I2C_SCL GPIO_NUM_7
#define I2C_SDA GPIO_NUM_6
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

void app_main(void)
{
    uint8_t data[14];
    ESP_ERROR_CHECK(i2c_master_init());
    ESP_LOGI(TAG, "I2C initialized successfully");
    mpuReadfromReg(0x75, data, 1);
    ESP_LOGI(TAG, "%X", data[0]);
    mpuWriteReg(0x6B, 0); // MPU configuration
    mpuWriteReg(0x19, 7); // sample rate 1KHz
    mpuWriteReg(0x1C, 0);  // ACC FS Range ±2g
    mpuWriteReg(0x1B, 0);  // GYR FS Range ±250º/s
    while (1)
    {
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
        ESP_LOGI(TAG, "\nx=%.2f\ty=%.2f\tz=%.2f\nT=%.2f\nGx=%.2f\tGy=%.2f\tGz=%.2f", xg, yg, zg, tg, gxg, gyg, gzg);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}