#include "usart.h"

void usart_init(USART_TypeDef *usart)
{
    volatile uint32_t dummy;

    /* Enable GPIOA clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN_Msk;

    dummy = RCC->AHB1ENR;
    dummy = RCC->AHB1ENR;

    /* Enable USART2 clock */
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN_Msk;

    dummy = RCC->APB1ENR;
    dummy = RCC->APB1ENR;

    /* PA2 = USART2_TX, PA3 = USART2_RX */
    GPIOA->MODER &= ~(GPIO_MODER_MODE2_Msk |
                      GPIO_MODER_MODE3_Msk);

    GPIOA->MODER |= (0b10 << GPIO_MODER_MODE2_Pos) |
                    (0b10 << GPIO_MODER_MODE3_Pos);

    /* USART2 = AF7 */
    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFRL2 |
                       GPIO_AFRL_AFRL3);

    GPIOA->AFR[0] |= (7 << GPIO_AFRL_AFSEL2_Pos) |
                     (7 << GPIO_AFRL_AFSEL3_Pos);

    /* 115200 baud @ 42 MHz PCLK1 */
    usart->BRR = 0x16D;

    /* Enable USART and transmitter */
    usart->CR1 |= USART_CR1_UE | USART_CR1_TE;
}

void usart_write(USART_TypeDef *usart, char c)
{
    usart->DR = c;
    while (!(usart->SR & USART_SR_TC));
}
