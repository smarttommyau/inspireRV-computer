#ifndef _CH32V003_I2C_H
#define _CH32V003_I2C_H

#include <string.h>
#include "ch32v003fun.h"
#include <stdio.h>

#define I2C_AFIO_PCFR1_RESET_MASK	(0xFFBFFFFD)

#if defined (I2C_PINS_SCLPD1_SDAPD0)
	#define I2C_PORT_RCC	RCC_APB2Periph_GPIOD
	#define I2C_PORT		GPIOD
	#define I2C_PIN_SCL 	1
	#define I2C_PIN_SDA 	0
	#define I2C_AFIO_PCFR1	(1<<1)
#elif defined(I2C_PINS_SCLPC5_SDAPC6)
	#define I2C_PORT_RCC	RCC_APB2Periph_GPIOC
	#define I2C_PORT		GPIOC
	#define I2C_PIN_SCL 	5
	#define I2C_PIN_SDA 	6
	#define I2C_AFIO_PCFR1	(1<<22)
#else
	#define I2C_PINS_SCLPC2_SDAPC1
	#define I2C_PORT_RCC	RCC_APB2Periph_GPIOC
	#define I2C_PORT		GPIOC
	#define I2C_PIN_SCL 	2
	#define I2C_PIN_SDA 	1
	#define I2C_AFIO_PCFR1	0x00
#endif

#if !defined (I2C_CLKRATE)
	#define I2C_CLKRATE 	100000
#endif
#define I2C_PRERATE 		2000000
#define I2C_DUTY

#define I2C_TIMEOUT_MAX 	2000
#define I2C_STAR1_ERR_MASK	(	I2C_STAR1_PECERR 	| \
								I2C_STAR1_OVR 	 	| \
								I2C_STAR1_AF		| \
								I2C_STAR1_ARLO		| \
								I2C_STAR1_BERR		 )

#define I2C_INT_EN_MASK (I2C_CTLR2_ITBUFEN | I2C_CTLR2_ITEVTEN | I2C_CTLR2_ITERREN)

typedef enum
{
    I2C_RESULT_OK = 0,
    I2C_TIMEOUT_NOT_BUSY,
    I2C_TIMEOUT_NO_ACK
}i2c_result_e;

typedef enum
{
	I2C_REGADDR_1B = 0,
	I2C_REGADDR_2B
}i2c_regAddr_bytes_e;

void i2c_init();
void i2c_setup();
i2c_result_e i2c_write( uint16_t devAddr,
						uint16_t regAddr,
						i2c_regAddr_bytes_e regAddrBytes,
						uint8_t *data, uint8_t sz);
i2c_result_e i2c_read(	uint16_t devAddr,
						uint16_t regAddr,
						i2c_regAddr_bytes_e regAddrBytes,
						uint8_t *data, uint8_t sz);
i2c_result_e i2c_scan();
i2c_result_e i2c_ping(uint8_t addr, uint8_t *found) ;

i2c_result_e i2c_write_pages(uint16_t devAddr, uint16_t regAddr, i2c_regAddr_bytes_e regAddrBytes, uint8_t *data, uint16_t sz);
i2c_result_e i2c_read_pages(uint16_t devAddr, uint16_t regAddr, i2c_regAddr_bytes_e regAddrBytes, uint8_t *data, uint16_t sz);

#ifdef CH32V003_I2C_IMPLEMENTATION

static inline uint32_t i2c_chk_evt(uint32_t event_mask);

#ifdef I2C_MODE_IRQ
	volatile uint8_t *i2c_data_ptr;
	volatile uint8_t i2c_xfer_sz;
	volatile uint8_t i2c_irq_state;
#endif
volatile uint16_t i2c_err_flags;
static inline uint16_t i2c_get_last_err(void);
static inline uint16_t i2c_get_last_err(void)
{
	uint16_t result = i2c_err_flags;
	i2c_err_flags = 0;
	return result;
}

void i2c_init()
{
	RCC->APB2PCENR |= I2C_PORT_RCC | RCC_APB2Periph_AFIO;
	RCC->APB1PCENR |= RCC_APB1Periph_I2C1;
	I2C_PORT->CFGLR &= ~(0x0F<<(4*I2C_PIN_SDA));
	I2C_PORT->CFGLR |= (GPIO_Speed_10MHz | GPIO_CNF_OUT_OD_AF)<<(4*I2C_PIN_SDA);
	I2C_PORT->CFGLR &= ~(0x0F<<(4*I2C_PIN_SCL));
	I2C_PORT->CFGLR |= (GPIO_Speed_10MHz | GPIO_CNF_OUT_OD_AF)<<(4*I2C_PIN_SCL);
	AFIO->PCFR1 &= I2C_AFIO_PCFR1_RESET_MASK;
	AFIO->PCFR1 |= I2C_AFIO_PCFR1;

	i2c_setup();
}

void i2c_setup()
{
	uint16_t tmpu16;
	i2c_err_flags = 0;
	RCC->APB1PRSTR |= RCC_APB1Periph_I2C1;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_I2C1;

	tmpu16 = I2C1->CTLR2;
	tmpu16 &= ~I2C_CTLR2_FREQ;
	tmpu16 |= (FUNCONF_SYSTEM_CORE_CLOCK/I2C_PRERATE)&I2C_CTLR2_FREQ;
	I2C1->CTLR2 = tmpu16;

#if (I2C_CLKRATE <= 100000)
	tmpu16 = ( FUNCONF_SYSTEM_CORE_CLOCK / (2*I2C_CLKRATE) ) & I2C_CKCFGR_CCR;
#else
	#ifndef I2C_DUTY
		tmpu16 = ( FUNCONF_SYSTEM_CORE_CLOCK / ( 3*I2C_CLKRATE ) ) & I2C_CKCFGR_CCR;
	#else
		tmpu16 = ( FUNCONF_SYSTEM_CORE_CLOCK / ( 25*I2C_CLKRATE ) ) & I2C_CKCFGR_CCR;
		tmpu16 |= I2C_CKCFGR_DUTY;
	#endif
	tmpu16 |= I2C_CKCFGR_FS;
#endif
	I2C1->CKCFGR = tmpu16;
#ifdef I2C_MODE_IRQ
	NVIC_EnableIRQ(I2C1_EV_IRQn);
	NVIC_EnableIRQ(I2C1_ER_IRQn);
	i2c_irq_state = 0;
	I2C1->CTLR1 |= I2C_NACKPosition_Next;
#endif
	I2C1->CTLR1 |= I2C_CTLR1_PE;
}

static inline uint32_t i2c_chk_evt(uint32_t event_mask)
{
	uint32_t status = I2C1->STAR1 | ( I2C1->STAR2<<16 );
	return ( status & event_mask ) == event_mask;
}

i2c_result_e i2c_ping(uint8_t addr, uint8_t *found)
{
    i2c_result_e result = I2C_RESULT_OK;
	int32_t timeout = I2C_TIMEOUT_MAX;
	uint8_t reply = 1;
	while((I2C1->STAR2 & I2C_STAR2_BUSY) && (timeout--));
	if(timeout==-1)  	return I2C_TIMEOUT_NOT_BUSY;
	I2C1->CTLR1 |= I2C_CTLR1_START;
	while(!i2c_chk_evt(I2C_EVENT_MASTER_MODE_SELECT));
	I2C1->DATAR = (addr<<1) & 0xFE;
	timeout = I2C_TIMEOUT_MAX;
	while((!i2c_chk_evt(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) && (timeout--));
	if(timeout==-1)		reply = 0;
	I2C1->CTLR1 |= I2C_CTLR1_STOP;
	if (found) *found = reply;
    return result;
}

i2c_result_e i2c_scan()
{
	uint8_t i, found;
    i2c_result_e result = I2C_RESULT_OK;
	printf("   ");
	for (i = 0; i < 16; i++) { printf("%3x", i); }
	for (i = 0; i <= 127; i++)
	{
		if (i % 16 == 0)
		{
			printf("\n%02x:", i & 0xF0);
		}
        result = i2c_ping(i, &found);
		if (result !=I2C_RESULT_OK) {printf("I2C Error!"); break;}
		if (found) 	        { printf(" %02x", i);}
		else 				{ printf(" XX"); }
	}
	printf("\n\n");
    return result;
}

i2c_result_e i2c_write( uint16_t devAddr,
						uint16_t regAddr,
						i2c_regAddr_bytes_e regAddrBytes,
						uint8_t *data, uint8_t sz)
{
	int32_t timeout;
	i2c_err_flags = 0x00;
#ifdef I2C_MODE_IRQ
	while(i2c_irq_state);
	i2c_xfer_sz = sz;
	i2c_data_ptr = data;
#endif
	timeout = I2C_TIMEOUT_MAX;
	while((I2C1->STAR2 & I2C_STAR2_BUSY) && (timeout--));
	if(timeout==-1)		return I2C_TIMEOUT_NOT_BUSY;
	I2C1->CTLR1 |= I2C_CTLR1_START;
	while(!i2c_chk_evt(I2C_EVENT_MASTER_MODE_SELECT));
	I2C1->DATAR = (devAddr<<1) & 0xFE;
	while((!i2c_chk_evt(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) && (timeout--));
	if(timeout==-1)		return I2C_TIMEOUT_NO_ACK;
	if (regAddrBytes)
	{
		I2C1->DATAR = (regAddr>>8) & 0xFF;
		while(!(I2C1->STAR1 & I2C_STAR1_TXE));
	}
	I2C1->DATAR = regAddr & 0xFF;
	while(!(I2C1->STAR1 & I2C_STAR1_TXE));

#ifdef I2C_MODE_IRQ
	I2C1->CTLR2 |= I2C_INT_EN_MASK;
	i2c_irq_state = 1;
#else
	while(sz--)
	{
		while(!(I2C1->STAR1 & I2C_STAR1_TXE));
		I2C1->DATAR = *data++;
	}
	while(!i2c_chk_evt(I2C_EVENT_MASTER_BYTE_TRANSMITTED));
	I2C1->CTLR1 |= I2C_CTLR1_STOP;
#endif
	return I2C_RESULT_OK;
}

i2c_result_e i2c_read(	uint16_t devAddr,
						uint16_t regAddr,
						i2c_regAddr_bytes_e regAddrBytes,
						uint8_t *data, uint8_t sz)
{
	int32_t timeout;
#ifdef I2C_MODE_IRQ
	while(i2c_irq_state);
	i2c_xfer_sz = sz;
	i2c_data_ptr = data;
#endif
	timeout = I2C_TIMEOUT_MAX;
	while((I2C1->STAR2 & I2C_STAR2_BUSY) && (timeout--));
	if(timeout == -1)		return I2C_TIMEOUT_NOT_BUSY;
	I2C1->CTLR1 |= I2C_CTLR1_START;
	while(!i2c_chk_evt(I2C_EVENT_MASTER_MODE_SELECT));
	I2C1->DATAR = (devAddr<<1) & 0xFE;
	timeout = I2C_TIMEOUT_MAX;
	while((!i2c_chk_evt(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) && (timeout--));
	if(timeout == -1)		return I2C_TIMEOUT_NO_ACK;
	if (regAddrBytes)
	{
		I2C1->DATAR = (regAddr>>8) & 0xFF;
		while(!(I2C1->STAR1 & I2C_STAR1_TXE));
	}
	I2C1->DATAR = regAddr & 0xFF;
	while(!(I2C1->STAR1 & I2C_STAR1_TXE));

	if (sz > 1) I2C1->CTLR1 |= I2C_CTLR1_ACK;
	I2C1->CTLR1 |= I2C_CTLR1_START;
	while(!i2c_chk_evt(I2C_EVENT_MASTER_MODE_SELECT));
	I2C1->DATAR = (devAddr<<1) | 0x01;
	timeout = I2C_TIMEOUT_MAX;
	while((!i2c_chk_evt(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED)) && (timeout--));
	if(timeout == -1)		return I2C_TIMEOUT_NO_ACK;
#ifdef I2C_MODE_IRQ
	I2C1->CTLR2 |= I2C_INT_EN_MASK;
	i2c_irq_state = 1;
	while (i2c_irq_state);
#else
    while(sz--)
	{
		if (!sz) I2C1->CTLR1 &= ~I2C_CTLR1_ACK;
		while(!(I2C1->STAR1 & I2C_STAR1_RXNE));
		*data++ = I2C1->DATAR;
    }
	I2C1->CTLR1 |= I2C_CTLR1_STOP;
#endif
	return I2C_RESULT_OK;
}

#ifdef I2C_MODE_IRQ
void I2C1_EV_IRQHandler(void) __attribute__((interrupt));
void I2C1_EV_IRQHandler(void)
{
	uint16_t star1, err __attribute__((unused));
	uint8_t sz = i2c_xfer_sz;
	star1 = I2C1->STAR1;
	if(star1 & I2C_STAR1_TXE)
	{
		if(sz--)
			I2C1->DATAR = *i2c_data_ptr++;
		if(!sz)
		{
			I2C1->CTLR2 &= ~I2C_INT_EN_MASK;
			i2c_irq_state = 0;
			while(!i2c_chk_evt(I2C_EVENT_MASTER_BYTE_TRANSMITTED));
			I2C1->CTLR1 |= I2C_CTLR1_STOP;
		}
	}
	if (star1 & I2C_STAR1_RXNE)
	{
		if(sz--)
		{
			if (sz == 1) I2C1->CTLR1 &= ~I2C_CTLR1_ACK;
			*i2c_data_ptr++ = I2C1->DATAR;
		}
		if (!sz)
		{
			I2C1->CTLR2 &= ~I2C_INT_EN_MASK;
			i2c_irq_state = 0;
			I2C1->CTLR1 |= I2C_CTLR1_STOP;
		}
	}
	i2c_xfer_sz = sz;
}

void I2C1_ER_IRQHandler(void) __attribute__((interrupt));
void I2C1_ER_IRQHandler(void)
{
	uint16_t star1, err __attribute__((unused));
	star1 = I2C1->STAR1;
	err = star1 & I2C_STAR1_ERR_MASK;
	if (err)
	{
		i2c_err_flags = err;
		i2c_setup();
		return;
	}
    else i2c_err_flags = 0;
}
#endif

i2c_result_e i2c_write_pages(uint16_t devAddr, uint16_t regAddr, i2c_regAddr_bytes_e regAddrBytes, uint8_t *data, uint16_t sz) {
    i2c_result_e result = I2C_RESULT_OK;
    uint8_t *data_ptr = data;
    uint8_t *data_end = data + sz;
    while (data_ptr < data_end) {
        uint16_t page_sz = data_end - data_ptr;
        if (page_sz > 64) {
            page_sz = 64;
        }
        result = i2c_write(devAddr, regAddr, regAddrBytes, data_ptr, page_sz);
        if (result != I2C_RESULT_OK) {
            break;
        }
        data_ptr += page_sz;
        regAddr += page_sz;
        Delay_Ms(5);
    }
    return result;
}

i2c_result_e i2c_read_pages(uint16_t devAddr, uint16_t regAddr, i2c_regAddr_bytes_e regAddrBytes, uint8_t *data, uint16_t sz) {
    i2c_result_e result = I2C_RESULT_OK;
    uint8_t *data_ptr = data;
    uint8_t *data_end = data + sz;
    while (data_ptr < data_end) {
        uint16_t page_sz = data_end - data_ptr;
        if (page_sz > 64) {
            page_sz = 64;
        }
        result = i2c_read(devAddr, regAddr, regAddrBytes, data_ptr, page_sz);
        if (result != I2C_RESULT_OK) {
            break;
        }
        data_ptr += page_sz;
        regAddr += page_sz;
        Delay_Ms(5);
    }
    return result;
}

#endif

#endif
