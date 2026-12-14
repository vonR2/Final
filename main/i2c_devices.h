//Header file for all i2c related configurations
#ifndef i2c_devices_h
#define i2c_devices_h
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#define SDA_LINE            38         //SDA GPIO
#define SCL_LINE            37         //SCL GPIO
#define I2C_FREQ_HZ         100000     //I2C Operating Frequency


#define MPU6050_ADDR       0x68     //AD0 tied to GND                    
#define LCD_ADDR_PRIMARY   0x27     //LCD's PCF8574 backpack Address

//data struct in order to group every reading in one accessible struct
typedef struct {
    float ax, ay, az;   // acceleration in g
    float gx, gy, gz;   // rotation in degrees per second
    float temp_c;       // temperature in °C
} mpu_data_t;

//I2C related function
esp_err_t I2C_INIT(void);
void I2C_SCAN(void);

//MPU6050 related function
esp_err_t MPU_INIT(void);
esp_err_t MPU_READ(mpu_data_t *out);

//LCD related function
esp_err_t LCD_INIT(void);

void LCD_CLEAR(void);
void LCD_SET_CURSOR(uint8_t col, uint8_t row);
void LCD_PRINT(const char *text);
void LCD_SHOW(const char *line1, const char *line2);

#endif


