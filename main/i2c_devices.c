#include "i2c_devices.h"
#include "esp_idf_version.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"
#include "esp_log.h"

#include <stdio.h>


static i2c_master_bus_handle_t bus_handle = NULL;
static i2c_master_dev_handle_t mpu_handle = NULL;
static i2c_master_dev_handle_t lcd_handle = NULL;


/*
Title: Add device
Description: Attaches one device to the I2C bus and fills in its handle
Parameter: uint8_t addr (I2C address of the device), i2c_master_dev_handle_t *handle (handle to fill in)
Return type: esp_err_t (ESP_OK if the device was attached)
*/
static esp_err_t ADD_DEVICE(uint8_t addr, i2c_master_dev_handle_t *handle)
{
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address  = addr,
        .scl_speed_hz    = I2C_FREQ_HZ,
    };
    return i2c_master_bus_add_device(bus_handle, &cfg, handle);
}




/*
Title: I2C Initialization
Description: Initializes the I2C bus on GPIO 38/37 and attaches the MPU6050
Parameter: None
Return type: esp_err_t (ESP_OK if the bus and the MPU6050 were set up)
*/
esp_err_t I2C_INIT(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port          = I2C_NUM_0,
        .sda_io_num        = SDA_LINE,
        .scl_io_num        = SCL_LINE ,
        .clk_source        = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,
    };

    esp_err_t err = i2c_new_master_bus(&bus_cfg, &bus_handle);
    if (err != ESP_OK){
        printf("I2C init failed: %s\n", esp_err_to_name(err));
        return err;
    }
    return ADD_DEVICE(MPU6050_ADDR, &mpu_handle);
}


/*
Title: I2C Scanner
Description: Finds devices connected to the I2C bus and prints their addresses
Parameter: None
Return type: void
*/
void I2C_SCAN(void){

    int found = 0;
    printf("Scanning I2C bus \nSDA=%d\nSCL=%d\n", SDA_LINE, SCL_LINE);
    for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
        if (i2c_master_probe(bus_handle, addr, 50) == ESP_OK) {
            printf("  device found at 0x%02X\n", addr);
            found++;
        }
    }
    if (found == 0) {
        printf("  no devices found\n");
    }
}


#define MPU_REG_PWR_MGMT_1  0x6B //Wake up register
#define MPU_REG_WHO_AM_I    0x75 //MPU ID register


/*
Title: MPU6050 Initialization
Description: Wakes the MPU6050 module and reports its status (WHO_AM_I ID)
Parameter: None
Return type: esp_err_t (ESP_OK if the MPU6050 responded)
*/
esp_err_t MPU_INIT(void){

    uint8_t wake[2] = {MPU_REG_PWR_MGMT_1, 0x00};
    esp_err_t err = i2c_master_transmit(mpu_handle, wake, 2, 100);
    if (err != ESP_OK) {
        printf("MPU-6050 not responding at 0x%02X\n", MPU6050_ADDR);
        return err;
    }

    uint8_t reg = MPU_REG_WHO_AM_I;
    uint8_t id = 0;

    if (i2c_master_transmit_receive(mpu_handle, &reg, 1, &id, 1, 100) == ESP_OK){

        printf("MPU6050 WHO_AM_I: 0x%02X\n", id);
    }
    return ESP_OK;
}


#define MPU_ACCEL_XOUT 0x3B //first MPU data register (Accel X high byte)


/*
Title: MPU6050 Reader
Description: Burst-reads the accelerometer, temperature and gyroscope registers and converts them to g, degrees per second and degrees C
Parameter: mpu_data_t *out (struct to fill with the readings)
Return type: esp_err_t (ESP_OK if the read worked)
*/
esp_err_t MPU_READ(mpu_data_t *out){

    uint8_t reg = MPU_ACCEL_XOUT;
    int16_t Value_array[7];
    uint8_t raw[16];
    esp_err_t err = i2c_master_transmit_receive(mpu_handle, &reg, 1, raw, sizeof(raw), 100);


    if (err != ESP_OK) {
        return err;
    }


    for (int i = 0; i < 7; i++){

        Value_array[i] = (int16_t)((raw[2 * i] << 8) | raw[2 * i + 1]);    //joins the high and low byte into one signed 16-bit value
    }

    out->ax     = Value_array[0] / 16384.0f;
    out->ay     = Value_array[1] / 16384.0f;
    out->az     = Value_array[2] / 16384.0f;
    out->temp_c = Value_array[3] / 340.0f + 36.53f;
    out->gx     = Value_array[4] / 131.0f;
    out->gy     = Value_array[5] / 131.0f;
    out->gz     = Value_array[6] / 131.0f;
    return ESP_OK;
}


#define LCD_CS 0x01        //RS bit: 0 = command, 1 = character
#define LCD_EN 0x04        //Enable bit: the LCD reads the data when it goes from 1 to 0
#define LCD_BL 0x08        //Backlight bit: 1 = on


//LCD Configuration

/*
Title: LCD I2c connector
Description: Sends one byte to the LCD backpack (PCF8574), which sets its 8 output pins to match
Parameter: uint8_t data (byte to send)
Return type: void
*/
static void PCF_WRITE(uint8_t data){

    i2c_master_transmit(lcd_handle, &data, 1, 100);

}


/*
Title: LCD writer
Description: Sends 4 bits (top half of Bitsgroup) to the LCD and pulses EN so the LCD reads them
Parameter: uint8_t Bitsgroup (data in the top 4 bits), uint8_t mode (0 = command, LCD_CS = character)
Return type: void
*/
static void LCD_WRITE(uint8_t Bitsgroup, uint8_t mode){

    uint8_t data = (Bitsgroup & 0xF0) | mode | LCD_BL;    //keeps the top 4 data bits, adds the mode (RS) and keeps the backlight on
    PCF_WRITE(data | LCD_EN);                             //EN high: data placed on the LCD pins
    esp_rom_delay_us(1);
    PCF_WRITE(data & ~LCD_EN);                            //EN low: the falling edge makes the LCD read the data
    esp_rom_delay_us(50);                                 //gives the LCD time to process
}


/*
Title: LCD byte sender
Description: Sends one byte to the LCD as two 4-bit transfers (high half first)
Parameter: int8_t value (byte to send), uint8_t mode (0 = command, LCD_CS = character)
Return type: void
*/
static void LCD_SEND(int8_t value, uint8_t mode){
    LCD_WRITE(value & 0xF0, mode);      //high half
    LCD_WRITE(value << 4, mode);        //low half, moved up into the top 4 bits

}


/*
Title: LCD command
Description: Sends the LCD an instruction (RS = 0)
Parameter: uint8_t cmd (command byte, e.g. 0x01 = clear)
Return type: void
*/
static void lcd_cmd(uint8_t cmd)
{
    LCD_SEND(cmd, 0);
}


/*
Title: LCD character
Description: Sends the LCD a character to display at the cursor (RS = 1)
Parameter: char c (character to display)
Return type: void
*/
static void lcd_char(char c)
{
    LCD_SEND((uint8_t)c, LCD_CS);
}


/*
Title: LCD Initialization
Description: Finds the LCD at 0x27, attaches it and runs the start-up sequence (4-bit mode, 2 lines, display on)
Parameter: None
Return type: esp_err_t (ESP_OK if the LCD was found, ESP_ERR_NOT_FOUND if not)
*/
esp_err_t LCD_INIT(void){

    if (i2c_master_probe(bus_handle, 0x27, 50) == ESP_OK) {
        ADD_DEVICE(0x27, &lcd_handle);
    }
    else {
        ESP_LOGE("i2c", "LCD not found at 0x%02X", LCD_ADDR_PRIMARY);
        return ESP_ERR_NOT_FOUND;
    }

    esp_rom_delay_us(4500);                     //LCD power-up time
    LCD_WRITE(0x30, 0);                         //force 8-bit mode (x3)   
    esp_rom_delay_us(15);
    LCD_WRITE(0x30, 0);
    esp_rom_delay_us(15);
    LCD_WRITE(0x30, 0);
    LCD_WRITE(0x20, 0);                          //switch to 4-bit mode
    lcd_cmd(0x28);                               // 2 lines, 5x8 font
    lcd_cmd(0x0C);                               // turns the display on and cursor off
    lcd_cmd(0x06);                               // moves cursor right 
    LCD_CLEAR();

    return ESP_OK;
}



/*
Title: LCD clear
Description: Wipes the screen and moves the cursor to the top-left corner
Parameter: None
Return type: void
*/
void LCD_CLEAR(){

    lcd_cmd(0x01);                               // Wipes the screen
    esp_rom_delay_us(2000);                      // clearing takes about 1.5 ms
}


/*
Title: LCD set cursor
Description: Moves the LCD cursor to the chosen column and row
Parameter: uint8_t col (0-15), uint8_t row (0 = top, 1 = bottom)
Return type: void
*/
void LCD_SET_CURSOR(uint8_t col, uint8_t row)   {

    lcd_cmd(0x80 | (col + (row ? 0x40 : 0x00)));    //0x80 = set cursor command, line 2 starts at address 0x40
}


/*
Title: LCD print
Description: Prints a string at the current cursor position, stops at the end of the string or after 16 characters
Parameter: const char *text (string to print)
Return type: void
*/
void LCD_PRINT(const char *text){

    for (int i = 0; i < 16 && text[i] != '\0'; i++) {
        lcd_char(text[i]);
    }
}


/*
Title: LCD show
Description: Clears the LCD and prints line1 on the top row and line2 on the bottom row
Parameter: const char *line1 (text for the top row), const char *line2 (text for the bottom row, or NULL to leave it empty)
Return type: void
*/
void LCD_SHOW(const char *line1, const char *line2){

    LCD_CLEAR();
    LCD_PRINT(line1);
    if (line2 != NULL) {
        LCD_SET_CURSOR(0, 1);
        LCD_PRINT(line2);
    }


}