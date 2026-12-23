#include <stdio.h>
#include <stdlib.h>
#include "matrix_app.h"
#include "coding_space.h"
#ifdef MODULE_HAS_painting_space
#include "../painting_space/painting_space.h"
#endif

const color_t opcodeColor = {100, 0, 0};
const color_t valueColor = {0, 0, 100};
color_t pageground = {0, 10, 0};
color_t rvPointerColor = {.r = 150, .g = 150, .b = 150};
color_t rvPendownColor = {.r = 255, .g = 0, .b = 0};
color_t rvClearColor = {.r = 0, .g = 0, .b = 0};

#define _OPCODE_PEN                 0b00
#define _RVCODE_OPCODE_CLRSCREEN    0b00000
#define _RVCODE_OPCODE_TURT         0b00001
#define _RVCODE_OPCODE_PENRGB       0b00010
#define _RVCODE_OPCODE_SOUNDFREQ    0b00100
#define _RVCODE_OPCODE_SOUNDDUR     0b00101
#define _RVCODE_OPCODE_PROSPEED     0b00110
#define _RVCODE_OPCODE_TURT_POS     0b00111
#define _OPCODE_MOVE                0b01
#define _RVCODE_OPCODE_FD0          0b01000
#define _RVCODE_OPCODE_FD45         0b01001
#define _RVCODE_OPCODE_FD90         0b01010
#define _RVCODE_OPCODE_FD135        0b01011
#define _RVCODE_OPCODE_FD180        0b01100
#define _RVCODE_OPCODE_FD225        0b01101
#define _RVCODE_OPCODE_FD270        0b01110
#define _RVCODE_OPCODE_FD315        0b01111
#define _OPCODE_OPTION              0b10
#define _RVCODE_OPCODE_JUMPP1       0b10001
#define _RVCODE_OPCODE_JUMPP2       0b10010
#define _RVCODE_OPCODE_JUMPP3       0b10011
#define _RVCODE_OPCODE_JUMPP4       0b10100
#define _RVCODE_OPCODE_LOADCODE     0b10101
#define _RVCODE_OPCODE_LOADMUSIC    0b10110
#define _RVCODE_OPCODE_LOADPAINT    0b10111
#define _RVCODE_OPCODE_END          0b10000
#define _OPCODE_VARLOOP             0b11
#define _RVCODE_OPCODE_MINUSSKIP    0b11000
#define _RVCODE_OPCODE_LOOPVAR      0b11101
#define _RVCODE_OPCODE_ADDSKIP      0b11111
#define _RVCODE_OPCODE_RVAR         0b11100
#define _RVCODE_OPCODE_GVAR         0b11010
#define _RVCODE_OPCODE_BVAR         0b11001
#define _RVCODE_OPCODE_XVAR         0b11110
#define _RVCODE_OPCODE_YVAR         0b11011

#define _DIR_FD0                    8
#define _DIR_FD45                   7
#define _DIR_FD90                   -1
#define _DIR_FD135                  -9
#define _DIR_FD180                  -8
#define _DIR_FD225                  -7
#define _DIR_FD270                  1
#define _DIR_FD315                  9
#define _DIR_STOP                   0
// uint8_t opGroupExtraction(uint8_t received_message[8]);
// uint8_t opCodeExtraction(uint8_t received_message[8]);
// uint8_t varExtraction(uint8_t received_message[8]);
const uint32_t timeout_flash = 200;
uint32_t timeout_var_code = 150;
uint32_t timeout_line_code = 300;
uint8_t funcRun[8] = {0};
uint8_t numRun[8] = {0};
uint8_t programStored[64] = {0};
uint8_t opCodeStorage[4][7] = {0};// 4 pages, 7 lines
uint8_t opCodeToStored[28] ={0};
uint8_t currentPage = 1;
typedef struct rvCodeParts {
    char part;
    color_t current_color;
} rvCodeParts;
rvCodeParts rv_coding_board[64]={{.part = '0'}}; // 8x8 gameboard
int8_t pointerLocation = 36;

#ifndef FIRMWARE_BUILD_AS_MODULE
void matrix_save_opcode(uint16_t opcode_no, uint8_t *data) {
    if (opcode_no >= opcode_page_no_max) return;
    uint16_t page_no = opcode_addr_begin +
        opcode_no * sizeof_opcode_data_aspage + opcode_page_no;
    matrix_storage_save(page_no, sizeof_opcode_data_aspage, data,
        sizeof_opcode_data);
}

void matrix_load_opcode(uint16_t opcode_no, uint8_t *data) {
    if (opcode_no >= opcode_page_no_max) return;
    uint16_t page_no = opcode_addr_begin +
        opcode_no * sizeof_opcode_data_aspage + opcode_page_no;
    matrix_storage_load(page_no, data, sizeof_opcode_data);
}
#endif



int main(void) {
#ifndef FIRMWARE_BUILD_AS_MODULE
    SystemInit();
    ADC_init();
    i2c_init();
    init_storage();
#endif
    init_storage();
    printf("Game Start\n");
    for (int i = 0; i < NUM_LEDS; i++) {
        if(i <= 7 && i >=4){
            if((8-i) == currentPage){
                canvas[i].layer = PAGEGROUND_LAYER;
                canvas[i].color.r=200;
            }
            else{
                canvas[i].layer = PAGEGROUND_LAYER;
                canvas[i].color = pageground;
            }

        }
        else{
            canvas[i].layer = CLEARROUND_LAYER;
            canvas[i].color = clearground;
        }
    }
    currentPage = 1;
    //toCodingSpace(currentPage);
    flushCanvas();
    while (1) {
        Delay_Ms(200);
        int8_t user_input = matrix_pressed_two();
        if (user_input == no_button_pressed) {
            if (matrix_joy_1_pressed()) {
                printf("Enter Code loading screen!\n");
                choose_load_page(rv_code);
                Delay_Ms(500);
                printf("Exit Code loading screen!\n");
                //flushCanvas();

            } else if (matrix_joy_2_pressed()){
                brightness_control();
            } else if (matrix_joy_3_pressed()){
                // save paint
                for (int _code_line = 0; _code_line <_TOTAL_CODE_LINE; _code_line++) {
                   uint8_t _temp_page = _code_line/7;
                   uint8_t _temp_line = _code_line%7;
                //    opCodeToStored[_code_line] = 0;
                    //opCodeStorage 
                    opCodeToStored[_code_line] = opCodeStorage[_temp_page][_temp_line];
                //    for (int i = 7; i >= 0; i--) {
                    //    if(opCodeStorage[_temp_page][_temp_line][i]>0)
                            // if(i == 7)
                            //    opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x80;
                            // else if(i == 6)
                            //    opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x40;
                            // else if(i == 5)
                            //    opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x20;
                            // else if(i == 4)
                            //    opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x10;
                            // else if(i == 3)
                            //    opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x08;
                            // else if(i == 2)
                            //   opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x04;
                            // else if(i == 1)
                            //   opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x02;
                            // else if(i == 0)
                            //   opCodeToStored[_code_line] = opCodeToStored[_code_line]|0x01;
                //    }
                }
                printf("Exit Coding mode, entering save\n");
                choose_save_page(rv_code);
                printf("Exit Code saving screen!\n");
                //flushCanvas();
                //break;
            } else if (matrix_joy_4_pressed()){
                printf("Coding workspace\n");
                /*for (int _code_line = 0; _code_line <_TOTAL_CODE_LINE; _code_line++) {
                   uint8_t _temp_page = _code_line/7;
                   uint8_t _temp_line = _code_line%7;
                   for(int i = 7; i >= 0; i--){
                       printf("%d, ",opCodeStorage[_temp_page][_temp_line][i]);
                   }
                   printf("\n");
                }*/

                toCodingSpace(currentPage);

                //flushCanvas();
            } else if (matrix_joy_5_pressed()){
                printf("Run Result\n");
                rvCodeRun(1);
                toCodingSpace(currentPage);
            } else if (matrix_joy_6_pressed()){
                printf("Simulation workspace\n");
                // printf("Run Program\n");
                rvCodeRun(0);
                toCodingSpace(currentPage);
            } else if (matrix_joy_7_pressed()) {
                // save paint
                appChosen = rv_code;
                printf("Clear\n");
                Delay_Ms(500);
                break;
            } else if (matrix_joy_8_pressed()){
                for (int _code_line = 0; _code_line <7; _code_line++) {
                //    for(int i = 7; i >= 0; i--){
                    //    opCodeStorage[currentPage-1][_code_line][i]=0;
                //    }
                       opCodeStorage[currentPage-1][_code_line]=0;
                }
                for (int i = 8; i < NUM_LEDS; i++) {
                   canvas[i].layer = CLEARROUND_LAYER;
                   canvas[i].color = clearground;
                }
                flushCanvas();
            } else if (matrix_joy_9_pressed()){
                appChosen = rv_paint;
                printf("Exit paint mode, entering coding\n");
                Delay_Ms(500);
                break;
            }
            continue;
        }
        printf("User input: %d\n",user_input);

        // user sets canvas color
        if(user_input > 7){
            if(canvas[user_input].layer == CLEARROUND_LAYER){
                uint8_t code_line = (7-user_input/8);
                uint8_t code_bit = (user_input%8);
                canvas[user_input].layer = FOREGROUND_LAYER;

                if(code_bit < 3){
                    canvas[user_input].color = valueColor;
                } else{
                    canvas[user_input].color = opcodeColor;
                }
                //programStored[user_input] = 1;
                // opCodeStorage[currentPage-1][code_line][code_bit] = 1;
                opCodeStorage[currentPage-1][code_line] |= 1<<code_bit;// set code bit to 1
            }
            else {
                canvas[user_input].layer = CLEARROUND_LAYER;
                canvas[user_input].color = clearground;
                //programStored[user_input] = 0;
                uint8_t code_line = (7-user_input/8);
                uint8_t code_bit = (user_input%8);
                // opCodeStorage[currentPage-1][code_line][code_bit] = 0;
                opCodeStorage[currentPage-1][code_line] &= ~(1<<code_bit);// set code bit to 0
            }
            printf("Canvas[%d] set to R:%d G:%d B:%d\n", user_input, canvas[user_input].color.r, canvas[user_input].color.g, canvas[user_input].color.b);
            flushCanvas();
        }
        else if(user_input<8 && user_input>3){
            currentPage = (8-user_input);
            printf("Show Page %d | ", currentPage);
            toCodingSpace(currentPage);
            flushCanvas();
        }
    }
    return 0;
}


void rvCodeRun(uint8_t direct_result){
    //line one
    if(direct_result){
        timeout_var_code =1;
        timeout_line_code =1;
    }
    uint8_t opCode_line_storage[_TOTAL_CODE_LINE] = {0};
    uint8_t var_line_storage[_TOTAL_CODE_LINE] = {0};
    uint8_t opGrp_line_storage[_TOTAL_CODE_LINE] = {0};
    int8_t currentDirection = 8;
    pointerLocation = 36;
    //turtleBody = 28;
    int8_t rVariable = 7,gVariable=7,bVariable=7,xVariable=4,yVariable=4,loopVariable=0;
    uint8_t turtStatus = 1;
    uint8_t penStatus = 0;
    uint8_t line_run = 0;
    uint8_t var_run = 0;
    uint8_t jump_variable = 0;
    //uint8_t jump_var_flag = 0;
    uint16_t sound_freq = 1000;
    uint16_t sound_dur = 100;
    uint32_t timeout_f = timeout_flash;
    uint32_t timeout_lc = timeout_line_code;
    uint32_t timeout_varc = timeout_var_code;
    //uint8_t y_pos = 0;
    //uint8_t x_pos =0;
    char * ptr;
    for (ptr = (char *)rv_coding_board; ptr < (char *)(rv_coding_board + 64);
         ptr += sizeof(rvCodeParts)) {
        *(rvCodeParts *)ptr = (rvCodeParts){'0', rvClearColor};
    }
    printf("run here\n");
    for (int _code_line = 0; _code_line <_TOTAL_CODE_LINE; _code_line++) {
        uint8_t _temp_page = _code_line/7;
        uint8_t _temp_line = _code_line%7;
        uint8_t current_line = opCodeStorage[_temp_page][_temp_line];
        // opCode_line_storage[_code_line] = opCodeExtraction(opCodeStorage[_temp_page][_temp_line]);
        opCode_line_storage[_code_line] = current_line >> 3;// get 3-7 bits
        // opGrp_line_storage[_code_line] = opGroupExtraction(opCodeStorage[_temp_page][_temp_line]);
        opGrp_line_storage[_code_line] = current_line >> 6;//get 6-7 bits
        // var_line_storage[_code_line] = varExtraction(opCodeStorage[_temp_page][_temp_line]);
        var_line_storage[_code_line] = current_line & 0b00000111;// get 0-2 bits
        //if(opCode_line_storage[_code_line] > 0)
        printf("OP: %d | Line: %d, code: %d, var: %d\n",opGrp_line_storage[_code_line], _code_line,opCode_line_storage[_code_line], var_line_storage[_code_line]);
    }
    printf("enter loop\n");

    while (1){
        --timeout_f;
        --timeout_lc;
        /* 63 62 61 60 59 58 57 56
         * 55 54 53 52 51 50 49 48
         * 47 46 45 44 43 42 41 40
         * 39 38 37 36 35 34 33 32
         * 31 30 29 28 27 26 25 24
         * 23 22 21 20 19 18 17 16
         * 15 14 13 12 11 10 09 08
         * 07 06 05 04 03 02 01 00
         */
        if(timeout_lc == 0 && line_run <_TOTAL_CODE_LINE){
            //printf("Check lines %d of opgrp: %d | opcode: %d | value: %d\n", line_run,opGrp_line_storage[line_run],opCode_line_storage[line_run],var_line_storage[line_run]);
            //check opcode group
            if(opGrp_line_storage[line_run] == _OPCODE_MOVE){
                switch(opCode_line_storage[line_run]){
                    case _RVCODE_OPCODE_FD0:
                        currentDirection = _DIR_FD0;
                        break;
                    case _RVCODE_OPCODE_FD45:
                        currentDirection = _DIR_FD45;
                        break;
                    case _RVCODE_OPCODE_FD90:
                        currentDirection = _DIR_FD90;
                        break;
                    case _RVCODE_OPCODE_FD135:
                        currentDirection = _DIR_FD135;
                        break;
                    case _RVCODE_OPCODE_FD180:
                        currentDirection = _DIR_FD180;
                        break;
                    case _RVCODE_OPCODE_FD225:
                        currentDirection = _DIR_FD225;
                        break;
                    case _RVCODE_OPCODE_FD270:
                        currentDirection = _DIR_FD270;
                        break;
                    case _RVCODE_OPCODE_FD315:
                        currentDirection = _DIR_FD315;
                        break;
                    default:
                        currentDirection = _DIR_STOP;
                        break;
                }
                if(var_run == 0){
                    var_run = var_line_storage[line_run];
                    if(var_line_storage[line_run] == 0){
                        //printf("Line %d Code Done, Next Line | Head code %d\n", line_run, pointerLocation);
                        line_run++;
                        timeout_lc = timeout_line_code;
                     }
                }
            }
            else if(opGrp_line_storage[line_run] == _OPCODE_PEN){
                //printf("entered Pen Stage 1\n");
                switch(opCode_line_storage[line_run]){
                    case _RVCODE_OPCODE_TURT:
                        if(var_line_storage[line_run] == 1){
                            turtStatus = 1;
                        }
                        else{
                            turtStatus = 0;
                        }
                        break;
                    case _RVCODE_OPCODE_PROSPEED:
                        if(!direct_result){
                            timeout_var_code = 150 - ((int8_t)var_line_storage[line_run]-4)*40;
                            timeout_line_code = 300 - ((int8_t)var_line_storage[line_run]-4)*40;
                        }

                        break;
                    case _RVCODE_OPCODE_SOUNDDUR:
                        sound_dur = 50+var_line_storage[line_run]*100;
                        break;
                    case _RVCODE_OPCODE_SOUNDFREQ:
                        // switch(var_line_storage[line_run]){
                        //     case 0:
                        //         sound_freq = NOTE_C4;
                        //         break;
                        //     case 1:
                        //         sound_freq = NOTE_D4;
                        //         break;
                        //     case 2:
                        //         sound_freq = NOTE_E4;
                        //         break;
                        //     case 3:
                        //         sound_freq = NOTE_F4;
                        //         break;
                        //     case 4:
                        //         sound_freq = NOTE_G4;
                        //         break;
                        //     case 5:
                        //         sound_freq = NOTE_A4;
                        //         break;
                        //     case 6:
                        //         sound_freq = NOTE_B4;
                        //         break;
                        //     case 7:
                        //         sound_freq = NOTE_C5;
                        //         break;
                        //     default:
                        //         sound_freq = NOTE_C4;
                        //         break;
                        // }
                        sound_freq = rvCodeNotes[var_line_storage[line_run]];
                        matrix_play_tone(sound_freq,sound_dur);
                        break;
                    case _RVCODE_OPCODE_PENRGB:
                        if(var_line_storage[line_run]== 0){
                            penStatus = 0;
                        }
                        else{
                            penStatus = 1;
                                rvPendownColor.r = 36*rVariable * ((var_line_storage[line_run]&0x04)==0x04);
                                rvPendownColor.g = 36*gVariable * ((var_line_storage[line_run]&0x02)==0x02);
                                rvPendownColor.b = 36*bVariable * (var_line_storage[line_run]&0x01);
                            //printf("Leave Color R: %d, G: %d, B:%d\n",rvPendownColor.r, rvPendownColor.g, rvPendownColor.b);
                        }
                        break;
                    case _RVCODE_OPCODE_TURT_POS:
                        if(turtStatus == 1){
                            if(penStatus == 1){
                                rv_coding_board[pointerLocation] = (rvCodeParts){'0', rvPendownColor};
                            }
                            else{
                                rv_coding_board[pointerLocation] = (rvCodeParts){'0', rvClearColor};
                            }


                        }
                        switch(var_line_storage[line_run]){
                            case 0:
                                pointerLocation = 36;
                                break;
                            case 1:
                                pointerLocation = 56;
                                break;
                            case 2:
                                pointerLocation = 0;
                                break;
                            case 3:
                                pointerLocation = 7;
                                break;
                            case 4:
                                pointerLocation = 63;
                                break;
                            case 7:
                                pointerLocation = (yVariable * 8 + (7-xVariable));
                                break;
                            default:
                                //pointerLocation = pointerLocation;
                                break;
                        }
                        if(turtStatus == 1){
                            rv_coding_board[pointerLocation] = (rvCodeParts){'P', rvPointerColor};
                            logoDisplay();
                        }

                        break;
                    case _RVCODE_OPCODE_CLRSCREEN:
                        if((var_line_storage[line_run]&0x04)==0x04)
                            rvPendownColor.r = 36*rVariable;
                        else
                            rvPendownColor.r = 0;
                        if((var_line_storage[line_run]&0x02)==0x02)
                            rvPendownColor.g = 36*gVariable;
                        else
                            rvPendownColor.g = 0;
                        if((var_line_storage[line_run]&0x01)==0x01)
                            rvPendownColor.b = 36*bVariable;
                        else
                            rvPendownColor.b = 0;
                        for (ptr = (char *)rv_coding_board; ptr < (char *)(rv_coding_board + 64);
                             ptr += sizeof(rvCodeParts)) {
                            *(rvCodeParts *)ptr = (rvCodeParts){'0', rvPendownColor};
                        }
                        break;
                    default:
                        //currentDirection = _DIR_STOP;
                        break;
                }
                //printf("Pen Line %d Code Done, Next Line | Head code %d\n", line_run, pointerLocation);
                line_run++;
                timeout_lc = timeout_line_code;
            }
            else if(opGrp_line_storage[line_run] == _OPCODE_OPTION){
                switch(opCode_line_storage[line_run]){
                    case _RVCODE_OPCODE_LOADCODE:
                        break;
                    case _RVCODE_OPCODE_LOADMUSIC:
                        break;
                    case _RVCODE_OPCODE_LOADPAINT:
#ifdef MODULE_HAS_painting_space
                        printf("Load Paint %d\n", var_line_storage[line_run]);
                        load_paint(var_line_storage[line_run], led_array, 1);

                        for (int i = 0; i < NUM_LEDS; i++) {
                            rv_coding_board[i] = (rvCodeParts){'x', led_array[i]};
                            //canvas[i].color = led_array[i];
                        }
#endif
                        //flushCanvas();
                        break;
                    case _RVCODE_OPCODE_JUMPP1:
                        line_run = (var_line_storage[line_run]-1);
                        printf("-----Jump1 to line %d\n", line_run);
                        break;
                    case _RVCODE_OPCODE_JUMPP2:
                        line_run = 7+(var_line_storage[line_run]-1);
                        printf("-----Jump2 to line %d\n", line_run);
                        break;
                    case _RVCODE_OPCODE_JUMPP3:
                        line_run = 14+(var_line_storage[line_run]-1);
                        printf("-----Jump3 to line %d\n", line_run);
                        break;
                    case _RVCODE_OPCODE_JUMPP4:
                        line_run = 21+(var_line_storage[line_run]-1);
                        printf("-----Jump4 to line %d\n", line_run);
                        break;
                    case _RVCODE_OPCODE_END:
                        printf("END OpCode\n");
                        line_run = 29;
                        break;
                    default:
                        //currentDirection = _DIR_STOP;
                        break;
                }
                //printf("Option Line %d Code Done, Next Line | Head code %d\n", line_run, pointerLocation);
                line_run++;
                timeout_lc = timeout_line_code;
            }
            else if(opGrp_line_storage[line_run] == _OPCODE_VARLOOP){
                int8_t jp_temp = 0;
                switch(opCode_line_storage[line_run]){
                    case _RVCODE_OPCODE_RVAR:
                        rVariable = var_line_storage[line_run];
                        //if(jump_variable == 0)
                            jump_variable = 1;
                        break;
                    case _RVCODE_OPCODE_GVAR:
                        gVariable = var_line_storage[line_run];
                        //if(jump_variable == 0)
                            jump_variable = 2;
                        break;
                    case _RVCODE_OPCODE_BVAR:
                        bVariable = var_line_storage[line_run];
                        //if(jump_variable == 0)
                            jump_variable = 3;
                        break;
                    case _RVCODE_OPCODE_XVAR:
                        xVariable = var_line_storage[line_run];
                        //if(jump_variable == 0)
                            jump_variable = 4;
                        break;
                    case _RVCODE_OPCODE_YVAR:
                        yVariable = var_line_storage[line_run];
                        //if(jump_variable == 0)
                            jump_variable = 5;
                        break;
                    case _RVCODE_OPCODE_LOOPVAR:
                        loopVariable = var_line_storage[line_run];
                        //if(jump_variable == 0)
                            jump_variable = 6;
                        break;
                    case _RVCODE_OPCODE_MINUSSKIP:
                        switch(jump_variable){
                            case 1:
                                jp_temp = rVariable;
                                break;
                            case 2:
                                jp_temp = gVariable;
                               break;
                            case 3:
                                jp_temp = bVariable;
                                break;
                            case 4:
                                jp_temp = xVariable;
                               break;
                            case 5:
                                jp_temp = yVariable;
                               break;
                            case 6:
                                jp_temp = loopVariable;
                               break;
                            default:
                                break;
                        }
                        jp_temp-=var_line_storage[line_run];
                        //printf("LOOP minus at: %d\n",jp_temp);
                        if(jp_temp < 0){
                            line_run++;
                            //jump_var_flag = 0;
                            //printf("Skip the line %d\n",line_run);
                        }
                        switch(jump_variable){
                            case 1:
                                rVariable = jp_temp;
                                break;
                            case 2:
                                gVariable = jp_temp;
                               break;
                            case 3:
                                bVariable = jp_temp;
                                break;
                            case 4:
                                xVariable = jp_temp;
                               break;
                            case 5:
                                yVariable = jp_temp;
                               break;
                            case 6:
                                loopVariable = jp_temp;
                               break;
                            default:
                                break;
                        }
                        break;
                    case _RVCODE_OPCODE_ADDSKIP:
                        switch(jump_variable){
                            case 1:
                                jp_temp = rVariable;
                                break;
                            case 2:
                                jp_temp = gVariable;
                               break;
                            case 3:
                                jp_temp = bVariable;
                                break;
                            case 4:
                                jp_temp = xVariable;
                               break;
                            case 5:
                                jp_temp = yVariable;
                               break;
                            case 6:
                                jp_temp = loopVariable;
                               break;
                            default:
                                break;
                        }
                        jp_temp+=var_line_storage[line_run];
                        //printf("LOOP add ast: %d\n",jp_temp);
                        if(jp_temp>7){
                            line_run++;
                            //jump_var_flag = 0;
                            //printf("Skip the line %d\n",line_run);
                        }
                        switch(jump_variable){
                            case 1:
                                rVariable = jp_temp;
                                break;
                            case 2:
                                gVariable = jp_temp;
                               break;
                            case 3:
                                bVariable = jp_temp;
                                break;
                            case 4:
                                xVariable = jp_temp;
                               break;
                            case 5:
                                yVariable = jp_temp;
                               break;
                            case 6:
                                loopVariable = jp_temp;
                               break;
                            default:
                                break;
                        }
                        break;
                    default:
                        //currentDirection = _DIR_STOP;
                        break;
                }
                //printf("Loop Line %d Code Done, Next Line | Head code %d\n", line_run, pointerLocation);
                line_run++;
                timeout_lc = timeout_line_code;
            }
            /*else {
                //printf("Else Line %d Code Done, Next Line | Head code %d\n", line_run, pointerLocation);
                line_run++;
                timeout_lc = timeout_line_code;
            }*/

        }
        if(opGrp_line_storage[line_run] == _OPCODE_MOVE){
            //value round up check finished
            if(var_run>0){
                --timeout_varc;
                if(timeout_varc == 0){
                    if(penStatus == 1){
                       rv_coding_board[pointerLocation] = (rvCodeParts){'x', rvPendownColor};
                    }
                    else{
                        rv_coding_board[pointerLocation] = (rvCodeParts){'0', rvClearColor};
                    }
                    if((pointerLocation+currentDirection)<64 && pointerLocation+currentDirection>=0){
                        //printf("TH+: %d | TH %d\n", (pointerLocation+currentDirection)/8, (pointerLocation)/8);
                        if(currentDirection == _DIR_FD90 || currentDirection == _DIR_FD270){
                            if((pointerLocation+currentDirection)/8 == (pointerLocation)/8){
                                pointerLocation += currentDirection;
                            }
                        }
                        else if(currentDirection == _DIR_FD45 || currentDirection == _DIR_FD135){
                            if(pointerLocation%8!=0){
                                pointerLocation += currentDirection;
                            }
                        }
                        else if(currentDirection == _DIR_FD225 || currentDirection == _DIR_FD315){
                            if(pointerLocation%8!=7){
                                pointerLocation += currentDirection;
                            }
                        }
                        else{
                            pointerLocation += currentDirection;
                        }

                    }

                    var_run--;
                    timeout_varc = timeout_var_code;
                    //show map
                    /*for(int i = 63; i >0; i--){
                        printf("%c, ",rv_coding_board[i].part);
                        if(i%8==0){
                            printf("\n");
                        }
                    }*/
                    if(var_run == 0){
                        printf("Moving Group - Line code ran %d | Head num: %d\n", line_run, pointerLocation);
                        line_run++;
                        timeout_lc = timeout_line_code;
                    }
                }
            }
        }
        if(timeout_f == (timeout_flash/2)){
            if(turtStatus == 1){
                //printf("Print Pointer show\n");
                rv_coding_board[pointerLocation] = (rvCodeParts){'P', rvPointerColor};

            }
            logoDisplay();
        } else if(timeout_f == 0){
           /* if(turtStatus == 1){
                printf("Print Pointer hide\n");
                rv_coding_board[pointerLocation] = (rvCodeParts){'0', pointer_status};
                //logoDisplay();
            }*/
            if(penStatus == 1){
              rv_coding_board[pointerLocation] = (rvCodeParts){'x', rvPendownColor};
            }
            else{
              rv_coding_board[pointerLocation] = (rvCodeParts){'0', rvClearColor};
            }


            logoDisplay();
            timeout_f = timeout_flash;
        }


        if (matrix_joy_4_pressed()) {
            printf("Break the loop\n");
            break;
        }

    }
}

// uint8_t opGroupExtraction(uint8_t received_message[8]){
//     uint8_t opcodeGroup = 0;
//     for (int i = 7; i > 5; i--) {
//         if(received_message[i]>0)
//             if(i == 7){
//                 opcodeGroup = opcodeGroup|0x02;
//             }
//             else if(i == 6){
//                 opcodeGroup = opcodeGroup|0x01;
//             }
//     }
//     return opcodeGroup;
// }

// uint8_t opCodeExtraction(uint8_t received_message[8]){
//     uint8_t extracted_code = 0;
//     for (int i = 7; i > 2; i--) {
//         extracted_code = extracted_code|((received_message[i]>0)<<(i-3));
//         // if(received_message[i]>0)
//             // if(i == 7){
//             //     extracted_code = extracted_code|0x10;
//             // }
//             // else if(i == 6){
//             //     extracted_code = extracted_code|0x08;
//             // }
//             // else if(i == 5)
//             //     extracted_code = extracted_code|0x04;
//             // else if(i == 4)
//             //     extracted_code = extracted_code|0x02;
//             // else if(i == 3)
//             //     extracted_code = extracted_code|0x01;
    
//     }
//     return extracted_code;
// }

// uint8_t varExtraction(uint8_t received_message[8]){
//     uint8_t extracted_var = 0;
//     for (int i = 2; i >= 0; i--) {
//         if(received_message[i]>0)
//             if(i == 2)
//                 extracted_var = extracted_var|0x04;
//             else if(i == 1)
//                 extracted_var = extracted_var|0x02;
//             else if(i == 0)
//                 extracted_var = extracted_var|0x01;
//     }
//     return extracted_var;
// }
void toCodingSpace(uint8_t curr_page){
   printf("Coding workspace Page %d\n", curr_page);
   /*for(int i = 63; i >0; i--){
       printf("%c, ",rv_coding_board[i].part);
       if(i%8==0){
           printf("\n");
       }
   }*/
   clear();
   for (int i = 0; i < 7; i++) {
       for (int j = 7; j >= 0; j--){
           if(opCodeStorage[curr_page-1][i] & (1<<j)){
               canvas[(56-i*8+j)].layer = opCodeStorage[curr_page-1][i]&(1<<j);
               if(j>2)
                   canvas[(56-i*8+j)].color = opcodeColor;
               else
                   canvas[(56-i*8+j)].color = valueColor;
           }
           else{
               canvas[(56-i*8+j)].layer = CLEARROUND_LAYER;
               canvas[(56-i*8+j)].color = clearground;
           }
       }
   }
   for (int i = 4; i <= 7; i++){
       canvas[i].layer = PAGEGROUND_LAYER;
       canvas[i].color = pageground;
       if((8-i)==currentPage){
           canvas[i].color.r = 200;
       }
   }
   flushCanvas();
}

/* 63 62 61 60 59 58 57 56
 * 55 54 53 52 51 50 49 48
 * 47 46 45 44 43 42 41 40
 * 39 38 37 36 35 34 33 32
 * 31 30 29 28 27 26 25 24
 * 23 22 21 20 19 18 17 16
 * 15 14 13 12 11 10 09 08
 * 07 06 05 04 03 02 01 00
 */

void logoDisplay(void){
    clear();
    for (int i = 0; i < 64; i++) {
        set_color(i, rv_coding_board[i].current_color);
    }
    /*for(int i = 63; i >0; i--){
        printf("%c, ",rv_coding_board[i].part);
        if(i%8==0){
            printf("\n");
        }
    }*/
    //printf("\n");
    sendLedArray();
}
