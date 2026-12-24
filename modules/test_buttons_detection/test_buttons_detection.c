#ifndef FIRMWARE_BUILD_AS_MODULE
#define CH32V003_I2C_IMPLEMENTATION
#endif
#include "ch32v003fun.h"
#include <stdio.h>
#include "Inspire3D-risc-v/driver.h"


int main(void) {
    #ifndef FIRMWARE_BUILD_AS_MODULE
    SystemInit();
    GPIO_ADCinit();
    #endif
    
    Delay_Ms(1000);


    printf("ADC initialized\n");
    while(1){
        int arrow_adc   = arrow_key_read_ADC();
        int abcd_adc    = abcd_key_read_ADC();
        int custom_adc   = GPIO_analogRead(GPIO_Ain1_A1);
        printf("ARROW KEY: %d\n" ,arrow_key_down(arrow_adc));
        printf("ABCD  KEY: %d\n"  ,abcd_key_down(abcd_adc));
        printf("CUSTOM KEY: %d\n"  ,custom_adc);
        // check single button pressed with beloww
        // arrow_key_pressed(arrow_adc, ARROW_UP) 
        Delay_Ms(50);
    }
}
