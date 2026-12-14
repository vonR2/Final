#include "io_hal.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"



//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

//RGB LED Section

/*
Title: RGB Initialization
Description: Sets the three RGB LED pins as outputs
Parameter: none
Return type: void
*/
void RGB_INIT(){
    //ensures proper GPIO functionality by reseting the GPIO itself from any previous commands
    gpio_reset_pin(BLUE_GP);
    gpio_reset_pin(GREEN_GP);
    gpio_reset_pin(RED_GP);
    //sets every RGB LED pin as an output
    gpio_set_direction(BLUE_GP, GPIO_MODE_OUTPUT);          
    gpio_set_direction(GREEN_GP, GPIO_MODE_OUTPUT);
    gpio_set_direction(RED_GP, GPIO_MODE_OUTPUT);
}

/*
Title: Blue RGB LED controller
Description: Turns the RGB LED Blue
Parameter: None
Return type: void
*/
void RGB_LED_BLUE(){    
    gpio_set_level(BLUE_GP, 1);
    gpio_set_level(GREEN_GP, 1);
    gpio_set_level(RED_GP, 1);

    gpio_set_level(BLUE_GP, 0);
}

/*
Title: Green RGB LED controller
Description: Turns the RGB LED Green
Parameter: None
Return type: void
*/
void RGB_LED_GREEN(){
    gpio_set_level(BLUE_GP, 1);
    gpio_set_level(GREEN_GP, 1);
    gpio_set_level(RED_GP, 1);

    gpio_set_level(GREEN_GP, 0);
}

/*
Title: Red RGB LED controller
Description: Turns the RGB LED Red
Parameter: None
Return type: void
*/
void RGB_LED_RED(){
    gpio_set_level(BLUE_GP, 1);
    gpio_set_level(GREEN_GP, 1);
    gpio_set_level(RED_GP, 1);

    gpio_set_level(RED_GP, 0);
}

/*
Title: RGB LED clearer
Description: Turns the RGB LED OFF
Parameter: None
Return type: void
*/
void RGB_LED_CLEAR(){

    gpio_set_level(BLUE_GP, 1);
    gpio_set_level(GREEN_GP, 1);
    gpio_set_level(RED_GP, 1);
}


//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------


//Keypad Matrix section

static const int row[4] = {18, 17, 16, 15};     //keypad rows 1-4 (keypad connector pins 8-5)
static const int col[4] = {7, 6, 5, 4};         //keypad columns 1-4 (keypad connector pins 4-1)

//key labels by position: keymap[row][column]
static const char keymap[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'},
};


/*
Title: Keypad Initialization
Description: Sets the keypad rows as outputs (HIGH = not being scanned) and the columns as inputs with internal pull-ups
Parameter: None
Return type: void
*/
void KEYPAD_INIT(void){

    for (int i = 0; i < 4; i++){
        gpio_reset_pin(row[i]);
        gpio_set_direction(row[i], GPIO_MODE_OUTPUT);
        gpio_set_level(row[i], 1);                          //row idle HIGH
    }
    for (int p = 0; p < 4; p++){
        gpio_reset_pin(col[p]);
        gpio_set_direction(col[p], GPIO_MODE_INPUT);
        gpio_set_pull_mode(col[p], GPIO_PULLUP_ONLY);       //the collumn reads HIGH unless a key pulls it low
    }
}


/*
Title: Keypad scan
Description: Scans the keypad once by pulling one row LOW at a time and checking which column reads LOW
Parameter: None
Return type: char - the key being held right now, or '\0' if none
*/
static char KEYPAD_SCAN(void){

    char key = '\0';

    for (int i = 0; i < 4; i++) {
        gpio_set_level(row[i], 0);
        esp_rom_delay_us(10);

        for (int p = 0; p < 4; p++) {
            if (gpio_get_level(col[p]) == 0){
                key = keymap[i][p];
                break;
            }
        }
        gpio_set_level(row[i], 1);
    }
    return key;
}


/*
Title: Keypad select
Description: Returns each key only once per press (holding a key does not repeat it) and debounces the press
Parameter: None
Return type: char - the newly pressed key, or '\0' if nothing new was pressed
*/
char KEYPAD_SELECT(void){

    static char last = '\0';
    char key = KEYPAD_SCAN();

    if (key == '\0') {                
        last = '\0';
        return '\0';
    }
    if (key == last) {
        return '\0';
    }

    vTaskDelay(pdMS_TO_TICKS(20));
    if (KEYPAD_SCAN() == key) {
        last = key;
        return key;
    }
    return '\0';
}

