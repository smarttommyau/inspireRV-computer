#ifndef SERVO_CONTROL_FUNCONFIG_H
#define SERVO_CONTROL_FUNCONFIG_H

#define CH32V003 1
#define FUNCONF_USE_DEBUGPRINTF 0
#define FUNCONF_USE_UARTPRINTF 1
#define FUNCONF_UART_PRINTF_BAUD 115200
#define FUNCONF_SYSTICK_USE_HCLK 1
#define GPIO_ADC_MUX_DELAY 1200

#define INTERNAL_INSPIRE_MATRIX 1
#define horizontalButtons 8
#define verticalButtons 8
#define NUM_LEDS (horizontalButtons * verticalButtons)
#define NUM_BUTTONS NUM_LEDS

#endif

#define SERVO_R0 GPIOv_from_PORT_PIN(GPIO_port_C, 6)
#define SERVO_R1 GPIOv_from_PORT_PIN(GPIO_port_C, 7)
#define SERVO_L0 GPIOv_from_PORT_PIN(GPIO_port_C, 5)
