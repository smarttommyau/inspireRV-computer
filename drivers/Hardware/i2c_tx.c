#include "i2c_tx.h"

#define I2C_START_GENERATED     0x00010003
#define I2C_ADDR_TRANSMITTED    0x00820003
#define I2C_BYTE_TRANSMITTED    0x00840003
#define I2C_checkEvent(n)       (((((uint32_t)I2C1->STAR1<<16) | I2C1->STAR2) & n) == n)

void I2C_init(void) {
  #if I2C_REMAP == 0
  RCC->APB2PCENR |= RCC_AFIOEN | RCC_IOPCEN;
  RCC->APB1PCENR |= RCC_I2C1EN;
  GPIOC->CFGLR = (GPIOC->CFGLR & ~(((uint32_t)0b1111<<(1<<2)) | ((uint32_t)0b1111<<(2<<2))))
                               |  (((uint32_t)0b1101<<(1<<2)) | ((uint32_t)0b1101<<(2<<2)));
  #elif I2C_REMAP == 1
  RCC->APB2PCENR |= RCC_AFIOEN | RCC_IOPDEN;
  RCC->APB1PCENR |= RCC_I2C1EN;
  AFIO->PCFR1    |= 1<<1;
  GPIOD->CFGLR = (GPIOD->CFGLR & ~(((uint32_t)0b1111<<(0<<2)) | ((uint32_t)0b1111<<(1<<2))))
                               |  (((uint32_t)0b1101<<(0<<2)) | ((uint32_t)0b1101<<(1<<2)));
  #elif I2C_REMAP == 2
  RCC->APB2PCENR |= RCC_AFIOEN | RCC_IOPCEN;
  RCC->APB1PCENR |= RCC_I2C1EN;
  AFIO->PCFR1    |= 1<<22;
  GPIOC->CFGLR = (GPIOC->CFGLR & ~(((uint32_t)0b1111<<(6<<2)) | ((uint32_t)0b1111<<(5<<2))))
                               |  (((uint32_t)0b1101<<(6<<2)) | ((uint32_t)0b1101<<(5<<2)));
  #else
    #warning Wrong I2C REMAP
  #endif

  I2C1->CTLR2 = 4;
  I2C1->CKCFGR = (FUNCONF_SYSTEM_CORE_CLOCK / (3 * I2C_CLKRATE))
               | I2C_CKCFGR_FS;
  I2C1->CTLR1 = I2C_CTLR1_PE;
}

void I2C_start(uint8_t addr) {
  while(I2C1->STAR2 & I2C_STAR2_BUSY);
  I2C1->CTLR1 |= I2C_CTLR1_START;
  while(!(I2C1->STAR1 & I2C_STAR1_SB));
  I2C1->DATAR = addr;
  while(!I2C_checkEvent(I2C_ADDR_TRANSMITTED));
}

void I2C_write(uint8_t data) {
  while(!(I2C1->STAR1 & I2C_STAR1_TXE));
  I2C1->DATAR = data;
}

void I2C_stop(void) {
  while(!(I2C1->STAR1 & I2C_STAR1_BTF));
  I2C1->CTLR1 |= I2C_CTLR1_STOP;
}
