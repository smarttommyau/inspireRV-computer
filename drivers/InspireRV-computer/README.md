# InspireRV-computer Driver

> **FIXME: draft**

## Overview
Hardware driver and emulator header for InspireRV-computer system.

## Files
- `driver.h`: Hardware driver definitions, ADC pin reading, and joypad calibration.
- WS2812B signal generation is shared from `drivers/Hardware/ws2812b_simple.h`.
- `Emu/`:
  - `driver.h`: Emulator headers for web simulation.
  - `index.html`: Web interface for InspireRV-computer emulator.


## Some Pins info
- R0 -> PC6
- R1 -> PC7
- L0 -> PA1
- L1 -> PC5
- A  -> PD0
- B  -> PD1
- IN -> PA2
- SCL -> PC2
- SDA -> PC1


| Net Name | MCU Pin | EXTI Line | ADC | Timers (Default & Remap) | Other Peripherals & Remaps |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **R0** | **PC6** | `EXTI6` | *None* | `TIM1_CH1` (Remap 1)<br>`TIM1_CH3N` (Remap 3) | `SPI_MOSI` (Default / Remap 1)<br>`I2C_SDA` (Remap 2 & 3)<br>`USART1_CTS` (Remap 2 & 3) |
| **R1** | **PC7** | `EXTI7` | *None* | `TIM1_CH2` (Remap 1 & 3)<br>`TIM2_CH2` (Remap 3) | `SPI_MISO` (Default / Remap 1)<br>`USART1_RTS` (Remap 2 & 3) |
| **L0** | **PC5** | `EXTI5` | *None* | `TIM1_ETR` (Default / Remap 1)<br>`TIM2_CH1_ETR` (Remap 1)<br>`TIM1_CH3` (Remap 3) | `SPI_SCK` (Default / Remap 1)<br>`I2C_SCL` (Remap 2 & 3)<br>`USART1_CK` (Remap 3) |
| **L1** | **PA1** | `EXTI1` | **ADC_IN1** | `TIM1_CH2` (Default & Remap 2) | `OPN0` (Op-Amp 0 inverting input)<br>`OSCI` (External crystal oscillator in) |
| **A** | **PD0** | `EXTI0` | *None* | `TIM1_CH1N` (Default & Remap 2) | `OPN1` (Op-Amp 1 inverting input)<br>`I2C_SDA` (Remap 1)<br>`USART1_TX` (Remap 1) |
| **B** | **PD1** | `EXTI1` | *None* | `TIM1_CH3N` (Default, Remap 1 & 2) | `SWIO` (1-wire debug/programming)<br>`ADC_ETR2` (External ADC trigger)<br>`I2C_SCL` (Remap 1)<br>`USART1_RX` (Remap 1) |
| **IN** | **PA2** | **`EXTI2`** | **ADC_IN0** | *None* | `OPP0` (Op-Amp 0 non-inverting input)<br>`OSCO` (External crystal oscillator out) |
| **SCL** | **PC2** | `EXTI2` | *None* | `TIM1_BKIN` (Default & Remap 2)<br>`TIM2_CH2` (Remap 1)<br>`TIM1_ETR` (Remap 3) | `I2C_SCL` (Default)<br>`USART1_RTS` (Default & Remap 1)<br>`ADC_ETR` (External ADC trigger, Remap 1) |
| **SDA** | **PC1** | `EXTI1` | *None* | `TIM1_BKIN` (Remap 1 & 3)<br>`TIM2_CH4` (Remap 1)<br>`TIM2_CH1_ETR` (Remap 2 & 3) | `I2C_SDA` (Default)<br>`SPI_NSS` (Default)<br>`USART1_RX` (Remap 3) |
