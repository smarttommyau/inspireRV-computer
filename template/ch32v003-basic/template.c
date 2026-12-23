#define TEMPLATE_NAME ch32v003_basic

#include "ch32v003fun.h"

int main(void) {
    SystemInit();
    while (1) {
        Delay_Ms(1000);
    }
}
