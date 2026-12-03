#include "uart.h"
#include "stm32f1xx.h"

#define UART_BAUDRATE 9600U

void UART_Init(void)
{
    SystemCoreClockUpdate();

    RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;

    GPIOA->CRH &= ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9);
    GPIOA->CRH |= GPIO_CRH_MODE9_0 | GPIO_CRH_CNF9_1;

    GPIOA->CRH &= ~(GPIO_CRH_MODE10 | GPIO_CRH_CNF10);
    GPIOA->CRH |= GPIO_CRH_CNF10_0;

    USART1->CR1 = 0U;
    USART1->CR2 = 0U;
    USART1->CR3 = 0U;
    USART1->BRR = (SystemCoreClock + (UART_BAUDRATE / 2U)) / UART_BAUDRATE;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void UART_Write(uint8_t data)
{
    while ((USART1->SR & USART_SR_TXE) == 0U);
    USART1->DR = data;
}

uint8_t UART_Read(void)
{
    while ((USART1->SR & USART_SR_RXNE) == 0U);
    return (uint8_t)(USART1->DR & 0xFFU);
}

void UART_WriteString(const char *str)
{
    while (*str != '\0') {
        UART_Write((uint8_t)(*str));
        str++;
    }
}

uint16_t UART_ReadLine(char *buf, uint16_t max_len)
{
    uint16_t idx = 0U;

    while (1) {
        uint8_t c = UART_Read();

        if (c == '\r' || c == '\n') {
            if (idx == 0U) {
                continue;
            }
            UART_Write('\r');
            UART_Write('\n');
            buf[idx] = '\0';
            return idx;
        }

        if (c == '\b' || c == 0x7FU) {
            if (idx > 0U) {
                idx--;
                UART_Write('\b');
                UART_Write(' ');
                UART_Write('\b');
            }
            continue;
        }

        if (idx < (uint16_t)(max_len - 1U)) {
            buf[idx++] = (char)c;
            UART_Write(c);
        }
    }
}