#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "io_hal.h"
#include "i2c_devices.h"

#define CORRECT_PIN    "1234"   // The correct PIN sequence
#define PIN_LEN        4        // number of digits in the PIN

#define GRANTED_MS     5000     // Delay that controls the access granted logic 
#define DENIED_MS      2000     // Delay that controls the access denied logic
#define SENSOR_MS      3000     // MPU6050 data reading delay(gyro, accel, temp)
#define CLEARED_MS     1000     // How long "cleared" message is displayed
#define HEARTBEAT_MS   1000     // how often "System running..." prints
#define LOOP_MS        20       // Keypad entries loop delay


static char pin[PIN_LEN + 1];    // tracks the PIN digits typed so far
static char mask[PIN_LEN + 1];    // the stars shown on LCD line 2
static int  count = 0;           // how many digits have been typed so far


/*
Title: Reset entry
Description: Wipes the LCD display
Parameter: None
Return type: void
*/
static void RESET_ENTRY(void){

    memset(pin, 0, sizeof(pin));        //fills every Top LCD text with 0
    memset(mask, 0, sizeof(mask));      //fills every Bottom LCD text with 0
    count = 0;                          //resets the keypad count
}


/*
Title: Show idle
Description: Puts the system in the idle state
Parameter: None
Return type: void
*/
static void SHOW_IDLE(void){

    RGB_LED_BLUE(); 
    LCD_SHOW("Enter Key Code:", "");  
}


/*
Title: Access denied
Description: Red LED and "Access Denied!" on the LCD for 2 seconds
Parameter: None
Return type: void
*/
static void ACCESS_DENIED(void){

    printf("Access Denied\n");
    RGB_LED_RED();
    LCD_SHOW("Access Denied!", NULL);
    vTaskDelay(pdMS_TO_TICKS(DENIED_MS));
}


/*
Title: Clear entry
Description: Handles the '*' key for clearing and resets the entry and returns to idle
Parameter: None
Return type: void
*/
static void CLEAR_ENTRY(void){

    printf("PIN entry cleared.\n");
    RESET_ENTRY();
    LCD_SHOW("Cleared!", NULL);
    vTaskDelay(pdMS_TO_TICKS(CLEARED_MS));
    SHOW_IDLE();
}


/*
Title: Show sensor screen
Description: Reads the MPU6050 and shows one screen of data on the LCD and Serial Monitor for 3 seconds
Parameter: screen - 0 = acceleration, 1 = gyroscope, 2 = temperature
Return type: void
*/
static void SHOW_SENSOR_SCREEN(int screen){

    mpu_data_t d;                           //used as a pointer that will extract specific information from the MPU-6050
    char line[17];

    if (MPU_READ(&d) != ESP_OK) {
        printf("MPU read failed\n");
        LCD_SHOW("MPU read failed", NULL);
    }
    else if (screen == 0) {
        printf("Accel (g): X=%.2f Y=%.2f Z=%.2f\n", d.ax, d.ay, d.az);
        snprintf(line, sizeof(line), "%.1f %.1f %.1f", d.ax, d.ay, d.az);
        LCD_SHOW("Accel X Y Z (g)", line);
    }
    else if (screen == 1) {
        printf("Gyro (dps): X=%.2f Y=%.2f Z=%.2f\n", d.gx, d.gy, d.gz);
        snprintf(line, sizeof(line), "%.0f %.0f %.0f", d.gx, d.gy, d.gz);
        LCD_SHOW("Gyro X Y Z dps", line);
    }
    else {
        printf("Temp: %.2f C\n", d.temp_c);
        snprintf(line, sizeof(line), "%.1f C", d.temp_c);
        LCD_SHOW("Temperature:", line);
    }
    vTaskDelay(pdMS_TO_TICKS(SENSOR_MS));
}


/*
Title: Access granted
Description: Turns on the Green LED and displays "Access Granted!" for 5 seconds on the LCD display | then Accel, Gyro and Temp for 3 seconds each
Parameter: None
Return type: void
*/
static void ACCESS_GRANTED(void){

    printf("Access Granted\n");
    RGB_LED_GREEN();
    LCD_SHOW("Access Granted!", NULL);
    vTaskDelay(pdMS_TO_TICKS(GRANTED_MS));

    for (int screen = 0; screen < 3; screen++) {            //for loop to display every MPU reading
        SHOW_SENSOR_SCREEN(screen);
    }
}


/*
Title: Handle digit
Description: Stores a digit at the time according to user input and checks the pin once 4 digits have been entered
Parameter: char key (Keypad input)
Return type: void
*/
static void HANDLE_DIGIT(char key){

    printf("Key pressed: %c\n", key);       //shows the key the user just pressed on the serial
    pin[count] = key;                       //Will store the pressed digit in the next slot in the array
    mask[count] = key;                      //Will store the pressed digit in the next slot in the array
    count++;                                //counts once and makes sure that whenever one key is pressed, both pin and mask have a free space for the next key input

    LCD_SET_CURSOR(0, 1);                   //sets the LCD cursor on the second line
    LCD_PRINT(mask);                        //Puts the currently pressed key on the next free slot in the LCD display

    if (count == PIN_LEN) {
        if (strcmp(pin, CORRECT_PIN) == 0) {
            ACCESS_GRANTED();
        }
        else {
            ACCESS_DENIED();
        }
        RESET_ENTRY();
        SHOW_IDLE();
    }
}


/*
Title: Main
Description: Initializes the hardware and I2C and then runs the authentication loop forever
Parameter: None
Return type: void
*/
void app_main(void)
{
    RGB_INIT();
    KEYPAD_INIT();

    if (I2C_INIT() == ESP_OK) {                     //checks if I2C was properly initizalized, if that is the case the I2C addresses are displayed on the serial monitor and MPU6050 and LCD are also initialized.
        printf("I2C bus ready\n");
        I2C_SCAN();
        MPU_INIT();
        LCD_INIT();
    }

    RESET_ENTRY();                                  //Clears the LCD screen
    SHOW_IDLE();                                    //Idle state logic

    TickType_t last_beat = xTaskGetTickCount();     //creates a counting variable that will drive the looping delay

    while (1) {                                     
        char key = KEYPAD_SELECT();             //keypad inputs

        if (key >= '0' && key <= '9') {         //Only accepts number inputs into the LCD and whenever "*" is pressed the LCD display is cleared
            HANDLE_DIGIT(key);
        }
        else if (key == '*') {
            CLEAR_ENTRY();
        }


        if (xTaskGetTickCount() - last_beat >= pdMS_TO_TICKS(HEARTBEAT_MS)) {       //Whenever the elapsed time is greater than 1second, then this if statement will print "system is running" on the serial
            printf("System running...\n");
            last_beat = xTaskGetTickCount();
        }   

        vTaskDelay(pdMS_TO_TICKS(LOOP_MS));             //looping delay
    }
}