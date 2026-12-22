#pragma once

#ifndef WS2812B_EMULATOR_PORT
#define WS2812B_EMULATOR_PORT 8000
#endif
#ifndef WS2812B_EMULATOR_HTML_PATH
#define WS2812B_EMULATOR_HTML_PATH "../../drivers/Inspire3D-display/Emu/index.html"
#endif

#include "buttons.h"
#include "open_html.h"
#include "ws2812b_simple.h"
#include "ws.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static uint16_t adc_arrow;
static uint16_t adc_abcd;
static bool inspire3d_ws_initialized;
#ifdef WAIT_WS_CONNECT
static bool WS_CONNECT;
#endif

static void inspire3d_emu_onopen(ws_cli_conn_t client) {
#ifndef DISABLE_VERBOSE
    printf("Inspire3D emulator connected: %s:%s\n",
        ws_getaddress(client), ws_getport(client));
#else
    (void)client;
#endif
#ifdef WAIT_WS_CONNECT
    WS_CONNECT = true;
#endif
}

static void inspire3d_emu_onmessage(
    ws_cli_conn_t client, const unsigned char *msg, uint64_t size, int type) {
    (void)client;
    (void)type;
    if (size != 2) {
        return;
    }

    if (msg[1] == 'D') {
        switch (msg[0]) {
        case 'w': adc_arrow = ARROW_UP_L; break;
        case 's': adc_arrow = ARROW_DOWN_L; break;
        case 'a': adc_arrow = ARROW_LEFT_L; break;
        case 'd': adc_arrow = ARROW_RIGHT_L; break;
        case 'i': adc_abcd = ABCD_A_L; break;
        case 'k': adc_abcd = ABCD_B_L; break;
        case 'j': adc_abcd = ABCD_C_L; break;
        case 'l': adc_abcd = ABCD_D_L; break;
        default: break;
        }
    } else if (msg[1] == 'U') {
        switch (msg[0]) {
        case 'w':
        case 's':
        case 'a':
        case 'd': adc_arrow = 0; break;
        case 'i':
        case 'k':
        case 'j':
        case 'l': adc_abcd = 0; break;
        default: break;
        }
    }
}

static void inspire3d_emu_onclose(ws_cli_conn_t client) {
#ifndef DISABLE_VERBOSE
    printf("Inspire3D emulator disconnected: %s\n", ws_getaddress(client));
#else
    (void)client;
#endif
#ifdef CLOSE_WS_ON_CLOSE
    exit(0);
#endif
}

static void inspire3d_emu_init(void) {
    if (inspire3d_ws_initialized) {
        return;
    }

    ws_socket(&(struct ws_server){
        .host = "127.0.0.1",
        .port = WS2812B_EMULATOR_PORT,
        .thread_loop = 1,
        .timeout_ms = 1000,
        .evs = {
            .onopen = inspire3d_emu_onopen,
            .onclose = inspire3d_emu_onclose,
            .onmessage = inspire3d_emu_onmessage
        }
    });
    inspire3d_ws_initialized = true;
    if (emulator_open_html(WS2812B_EMULATOR_HTML_PATH) != 0) {
        fprintf(stderr, "Failed to open emulator page: %s\n", WS2812B_EMULATOR_HTML_PATH);
    }
#ifdef WAIT_WS_CONNECT
    while (!WS_CONNECT) {}
#endif
}

void MY_I2C_init(){
    inspire3d_emu_init();
}

void WS2812BSimpleSend(GPIO_TypeDef *port, int pin, uint8_t *data, int len_in_bytes) {
    (void)port;
    (void)pin;
    WS2812BEmulatorSend(WS2812B_EMULATOR_PORT, data, len_in_bytes);
}

typedef enum
{
    I2C_RESULT_OK = 0,
    I2C_TIMEOUT_NOT_BUSY,
    I2C_TIMEOUT_NO_ACK
}i2c_result_e;

i2c_result_e EEPROM_write(uint16_t regAddr, uint8_t *data, uint16_t sz){
    printf("Writing to EEPROM\n");
    FILE *fp = fopen("eeprom.bin", "rb");
    char *temp;
    uint16_t size;
    if(fp == NULL){
        fp = fopen("eeprom.bin", "wb");
        if (fp == NULL)
        {
            return I2C_TIMEOUT_NOT_BUSY;
        }
        temp = malloc(sz + regAddr);
    }else{
    fseek(fp, 0, SEEK_END); // seek to end of file
    size = ftell(fp); // get current file pointer
    fseek(fp, 0, SEEK_SET); // seek back to beginning of file
    if(size < sz + regAddr){  
        size = sz  + regAddr;
        temp = malloc(sz+regAddr);
        fread(temp, 1, size, fp);
        // //write zeros till regAddr
        for(int i = size; i < regAddr; i++){
            temp[i] = 0;
        }
    }else{
        temp = malloc(size);
        fread(temp, 1, size, fp);
    }
    fclose(fp);
    }
    fp = fopen("eeprom.bin", "wb");
    if (fp == NULL)
    {
        return I2C_TIMEOUT_NOT_BUSY;
    }
    for(int i = 0; i < sz; i++){
        temp[regAddr + i] = data[i];
    }
    printf("test %zu\n", sizeof(temp));
    fwrite(temp, 1, size, fp);
    fclose(fp);
    return I2C_RESULT_OK;
}
#define void_EEPROM_write(regAddr, data, sz) EEPROM_write(regAddr, data, sz)

i2c_result_e EEPROM_read(uint16_t regAddr, uint8_t *data, uint16_t sz){
    FILE *fp = fopen("eeprom.bin", "rb");
    if (fp == NULL)
    {
        return I2C_TIMEOUT_NOT_BUSY;
    }
    fseek(fp, regAddr, SEEK_SET);
    fread(data, 1, sz, fp);
    fclose(fp);
    return I2C_RESULT_OK;
}
#define void_EEPROM_read(regAddr, data, sz) EEPROM_read(regAddr, data, sz)
// Detect arrow key press
typedef enum {
    ARROW_UP    = 1,
    ARROW_RIGHT = 2,
    ARROW_DOWN  = 3,
    ARROW_LEFT  = 4,
    ARROW_NOT_FOUND = -1
} ARROW_KEY;


ARROW_KEY arrow_key_down(uint16_t adc_reading){
    if(adc_reading >= ARROW_DOWN_L && adc_reading <= ARROW_DOWN_U){
        return ARROW_DOWN;
    } else if(adc_reading >= ARROW_RIGHT_L && adc_reading <= ARROW_RIGHT_U){
        return ARROW_RIGHT;
    } else if(adc_reading >= ARROW_UP_L && adc_reading <= ARROW_UP_U){
        return ARROW_UP;
    } else if(adc_reading >= ARROW_LEFT_L && adc_reading <= ARROW_LEFT_U){
        return ARROW_LEFT;
    }
    return ARROW_NOT_FOUND;
}

typedef enum {
    ABCD_A = 1,
    ABCD_B = 2,
    ABCD_C = 3,
    ABCD_D = 4,
    ABCD_NOT_FOUND = -1
} ABCD_KEY;

ABCD_KEY abcd_key_down(uint16_t adc_reading){
    if(adc_reading >= ABCD_D_U && adc_reading <= ABCD_D_L){
        return ABCD_D;
    } else if(adc_reading >= ABCD_C_L && adc_reading <= ABCD_C_U){
        return ABCD_C;
    } else if(adc_reading >= ABCD_B_L && adc_reading <= ABCD_B_U){
        return ABCD_B;
    } else if(adc_reading >= ABCD_A_L && adc_reading <= ABCD_A_U){
        return ABCD_A;
    }
    return ABCD_NOT_FOUND;
}


#ifdef _WIN32
#define NOMINMAX 1          // Prevent Windows.h from defining min and max macros
#define WIN32_LEAN_AND_MEAN // Exclude rarely-used stuff from Windows headers
#include <windows.h>
void SystemInit(void) {
    // Set the console to UTF-8 mode
    SetConsoleOutputCP(65001);
    // Get the current console mode
    DWORD consoleMode;
    GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &consoleMode);
    // Enable virtual terminal processing
    consoleMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), consoleMode);
}
#define Delay_Ms(milliseconds) Sleep(milliseconds)
#define Delay_Us(microseconds) Sleep((microseconds) / 1000)

static inline bool is_key_pressed(char capitalkey) {
    SHORT result =
        GetAsyncKeyState((int)capitalkey); // windows.h requires capital letters
    return (result & 0x8000) != 0;
}

#define arrow_up_pressed() is_key_pressed('W')  
#define arrow_down_pressed() is_key_pressed('S')
#define arrow_left_pressed() is_key_pressed('A')
#define arrow_right_pressed() is_key_pressed('D')

#define abcd_a_pressed() is_key_pressed('I')
#define abcd_b_pressed() is_key_pressed('K')
#define abcd_c_pressed() is_key_pressed('J')
#define abcd_d_pressed() is_key_pressed('L')

#elif defined(__APPLE__)
#include "system_mac.h"

#include <unistd.h>

#define SystemInit() pthread_init()
#define Delay_Ms(milliseconds) usleep((milliseconds) * 1000)
#define Delay_Us(microseconds) usleep(microseconds)

#define arrow_up_pressed() is_key_pressed(W_key)
#define arrow_down_pressed() is_key_pressed(S_key)
#define arrow_left_pressed() is_key_pressed(A_key)
#define arrow_right_pressed() is_key_pressed(D_key)

#define abcd_a_pressed() is_key_pressed(I_key)
#define abcd_b_pressed() is_key_pressed(K_key)
#define abcd_c_pressed() is_key_pressed(J_key)
#define abcd_d_pressed() is_key_pressed(L_key)

#elif defined(__linux__)
#include <unistd.h>

#define SystemInit() ((void)0)
#define Delay_Ms(milliseconds) usleep((milliseconds) * 1000)
#define Delay_Us(microseconds) usleep(microseconds)

#define arrow_up_pressed() false
#define arrow_down_pressed() false
#define arrow_left_pressed() false
#define arrow_right_pressed() false

#define abcd_a_pressed() false
#define abcd_b_pressed() false
#define abcd_c_pressed() false
#define abcd_d_pressed() false

#endif


uint16_t arrow_key_read_ADC(void){
    if(adc_arrow > 0){
        return adc_arrow;
    }
    if(arrow_up_pressed()){
        return ARROW_UP_L;
    }
    if(arrow_down_pressed()){
        return ARROW_DOWN_L;
    }
    if(arrow_left_pressed()){
        return ARROW_LEFT_L;
    }
    if(arrow_right_pressed()){
        return ARROW_RIGHT_L;
    }
    return 0; // random out of range value
}

// Layout of ABCD button:
//      A
//  C   B   D
uint16_t abcd_key_read_ADC(void){
    if(adc_abcd > 0){
        return adc_abcd;
    }
    if(abcd_a_pressed()){
        return ABCD_A_L;
    }
    if(abcd_c_pressed()){
        return ABCD_C_L;
    }
    if(abcd_b_pressed()){
        return ABCD_B_L;
    }
    if(abcd_d_pressed()){
        return ABCD_D_L;
    }
    return 0; // random out of range value
}

bool arrow_key_pressed(uint16_t adc_reading, ARROW_KEY detect_key){
    return (arrow_key_down(adc_reading) == detect_key);
}   
bool abcd_key_pressed(uint16_t adc_reading, ABCD_KEY detect_key) {
    return (abcd_key_down(adc_reading) == detect_key);
}
void ADC_init(void) {
    // Do nothing
}

void GPIO_ADCinit(){
    // Do nothing
}

uint16_t rnval;
uint16_t JOY_random(void) {
    rnval = (rnval >> 0x01) ^ (-(rnval & 0x01) & 0xB400);
    return rnval;
}

void JOY_setseed_default(void) { rnval = 0x1234; }

void JOY_setseed(uint16_t seed) { rnval = seed; }

// #define matrix_pressed_two() matrix_pressed(ADC_read)
