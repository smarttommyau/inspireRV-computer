#ifndef CODING_SPACE_H
#define CODING_SPACE_H

#define _TOTAL_CODE_LINE 28
#define opcode_size _TOTAL_CODE_LINE
#define opcode_addr_begin 54
#define sizeof_opcode_data 64
#define sizeof_opcode_data_aspage (sizeof_opcode_data / page_size)
#define opcode_addr_end (opcode_addr_begin + opcode_page_no_max - 1)
#define opcode_page_no 0
#define opcode_page_no_max 8
#define matrix_hori 16

#include "colors.h"

extern uint8_t opCodeStorage[4][7];
extern uint8_t opCodeToStored[28];
extern uint8_t currentPage;
extern const color_t opcodeColor;
extern const color_t valueColor;
extern color_t pageground;
extern color_t rvPointerColor;
extern color_t rvPendownColor;
extern color_t rvClearColor;

void matrix_save_opcode(uint16_t opcode_no, uint8_t *data);
void matrix_load_opcode(uint16_t opcode_no, uint8_t *data);
void rvCodeRun(uint8_t direct_result);
void toCodingSpace(uint8_t curr_page);
void logoDisplay(void);

#define save_opCode(opcode_no, data) matrix_save_opcode((opcode_no), (data))
#define load_opCode(opcode_no, data) matrix_load_opcode((opcode_no), (data))

#endif
