//header file for mapping gpio for the keypad and RGB LED
#ifndef IO_HAL_H
#define IO_HAL_H

//RGB LED GPIO mapping
#define BLUE_GP             14
#define GREEN_GP            13
#define RED_GP              12

//Function that control the RGB LED
void RGB_LED_BLUE(void);
void RGB_LED_GREEN(void);
void RGB_LED_RED(void);
void RGB_LED_CLEAR(void);
void RGB_INIT(void);

//Functions that control the KEYPAD logic
void KEYPAD_INIT(void);
char KEYPAD_SELECT(void);


#endif