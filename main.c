#include <stdint.h>
#include <stdio.h>
#include "usart.h"
#include "stm32f4xx.h"
//https://kleinembedded.com/stm32-without-cubeide-part-4-cmake-fpu-and-stm32-libraries/
#define LED_PIN 5

volatile uint32_t ticks;

void systick_handler()
{
  ticks++;
}

void delay_ms(uint32_t milliseconds)
{
  uint32_t start = ticks;
  uint32_t end = start + milliseconds;

  if (end < start) // handle overflow
  {
    while (ticks > start); // wait for ticks to wrap around to zero
  }

  while (ticks < end);
}

void clock_init(void)
{
 // Set HSE bypass (to use external clock on OSC_IN, not a crystal) and enable HSE
  RCC->CR |= RCC_CR_HSEBYP_Msk | RCC_CR_HSEON_Msk;
  while (!(RCC->CR & RCC_CR_HSERDY_Msk));


  // Enable power controller and set voltage scale mode 1
  RCC->APB1ENR |= RCC_APB1ENR_PWREN_Msk;
  volatile uint32_t dummy;
  dummy = RCC->APB1ENR;
  dummy = RCC->APB1ENR;

  PWR->CR &= ~PWR_CR_VOS_Msk;
  PWR->CR |= (0b10 << PWR_CR_VOS_Pos);

  
  // Configure flash controller for 3V3 supply and 84 MHz -> 2 wait states
  FLASH->ACR &= ~FLASH_ACR_LATENCY_Msk;
  FLASH->ACR |= FLASH_ACR_LATENCY_2WS;

  // Clear PLLM, PLLN, PLLP, and PLL source fields
  RCC->PLLCFGR &= ~(RCC_PLLCFGR_PLLM_Msk |
                    RCC_PLLCFGR_PLLN_Msk |
                    RCC_PLLCFGR_PLLP_Msk |
                    RCC_PLLCFGR_PLLSRC_Msk);

  // HSE = 8 MHz
  //
  // PLL input = 8 MHz / 4 = 2 MHz
  // VCO       = 2 MHz * 168 = 336 MHz
  // SYSCLK    = 336 MHz / 4 = 84 MHz
  //
  // PLLM = 4
  // PLLN = 168
  // PLLP = 4 (encoded as 01)
  // PLL source = HSE
  RCC->PLLCFGR |= ((4   << RCC_PLLCFGR_PLLM_Pos) |
                  (168 << RCC_PLLCFGR_PLLN_Pos) |
                  (1   << RCC_PLLCFGR_PLLP_Pos) |
                  RCC_PLLCFGR_PLLSRC_HSE);

  // AHB /1  -> HCLK  = 84 MHz (reset value, no change needed)
  // APB2 /1 -> PCLK2 = 84 MHz (reset value, no change needed)
  //
  // APB1 must be /2:
  // 84 MHz / 2 = 42 MHz
  RCC->CFGR &= ~RCC_CFGR_PPRE1_Msk;
  RCC->CFGR |= (0b100 << RCC_CFGR_PPRE1_Pos);

  // Enable PLL
  RCC->CR |= RCC_CR_PLLON_Msk;

  // Wait for PLL to lock
  while (!(RCC->CR & RCC_CR_PLLRDY_Msk));

  // Select PLL as SYSCLK
  RCC->CFGR &= ~RCC_CFGR_SW_Msk;
  RCC->CFGR |= RCC_CFGR_SW_PLL;

  // Wait until hardware confirms PLL is being used as SYSCLK
  while ((RCC->CFGR & RCC_CFGR_SWS_Msk) != RCC_CFGR_SWS_PLL);

  SystemCoreClockUpdate();

}

void main(void)
{

  clock_init();

  SysTick_Config(84000);
  __enable_irq();

  //GPIO Initialization
  RCC->AHB1ENR |= (1 << RCC_AHB1ENR_GPIOAEN_Pos);
  
  // do two dummy reads after enabling the peripheral clock, as per the errata
  volatile uint32_t dummy;
  dummy = RCC->AHB1ENR;
  dummy = RCC->AHB1ENR;

  GPIOA->MODER |= (1 << GPIO_MODER_MODER5_Pos);
  
  usart_init(USART2);

  while (1)
  {
    GPIOA->ODR ^= (1 << LED_PIN);
    printf("Bare metal STM32F4 running with C11 standard and printf support!\r\n");
    printf("Hello World!\r\n");
    delay_ms(500);

  }
}