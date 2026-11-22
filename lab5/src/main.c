#include "stm32f1xx.h"
#include "spi.h"

#define FONT_WIDTH 5

const uint8_t font[] = {
    0x7C, 0x8A, 0x92, 0xA2, 0x7C,
    0x00, 0x42, 0xFE, 0x02, 0x00,
    0x46, 0x8A, 0x92, 0x92, 0x62,
    0x44, 0x82, 0x92, 0x92, 0x6C,
    0x18, 0x28, 0x48, 0xFE, 0x08,
    0xE4, 0xA2, 0xA2, 0xA2, 0x9C,
    0x7C, 0x92, 0x92, 0x92, 0x4C,
    0x80, 0x8E, 0x90, 0xA0, 0xC0,
    0x6C, 0x92, 0x92, 0x92, 0x6C,
    0x64, 0x92, 0x92, 0x92, 0x7C
};

volatile uint8_t counter = 0;

void delay(uint32_t ticks)
{
    for (volatile uint32_t i = 0; i < ticks; i++)
    {
        __NOP();
    }
}

void display_cmd(uint8_t cmd)
{
    GPIOA->ODR &= ~GPIO_ODR_ODR4;
    GPIOA->ODR &= ~GPIO_ODR_ODR1;
    delay(1000);
    SPI1_Write(cmd);
    GPIOA->ODR |= GPIO_ODR_ODR4;
}

void display_data(uint8_t data)
{
    GPIOA->ODR &= ~GPIO_ODR_ODR4;
    GPIOA->ODR |= GPIO_ODR_ODR1;
    delay(1000);
    SPI1_Write(data);
    GPIOA->ODR |= GPIO_ODR_ODR4;
}

void display_init(void)
{
    GPIOA->ODR &= ~GPIO_ODR_ODR2;
    delay(10000);
    GPIOA->ODR |= GPIO_ODR_ODR2;
    delay(10000);

    uint8_t display_on = 0;
    display_cmd(0xAE | display_on);

    display_cmd(0x20);
    display_cmd(0x02);

    display_cmd(0x8D);
    display_cmd(0x14);

    display_cmd(0xA4);
    display_cmd(0xA6);

    display_on = 1;
    display_cmd(0xAE | display_on);
}

void display_clear(void)
{
    for (int p = 0; p <= 7; p++)
    {
        display_cmd(0xB0 | p);
        display_cmd(0x10 | 0x00);
        display_cmd(0x00);
        for (int i = 0; i < 128; i++)
        {
            display_data(0x00);
        }
    }
}

void display_set_pos(uint8_t page, uint8_t col)
{
    display_cmd(0xB0 | (page & 0x07));
    display_cmd(0x10 | ((col >> 4) & 0x0F));
    display_cmd(col & 0x0F);
}

uint8_t bitrev(uint8_t b)
{
    b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
    b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
    b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
    return b;
}

void PutChar(char x)
{
    uint8_t *pData = (uint8_t *) &font[(x - '0') * FONT_WIDTH];
    for (int i = 0; i < FONT_WIDTH; i++)
    {
        display_data(bitrev(*pData));
        pData++;
    }
    display_data(0x00);
}

void TIM1_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->APB2RSTR |= RCC_APB2RSTR_TIM1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM1RST;

    TIM1->PSC = 15999;
    TIM1->ARR = 999;

    TIM1->EGR |= TIM_EGR_UG;
    TIM1->SR &= ~TIM_SR_UIF;

    TIM1->DIER |= TIM_DIER_UIE;

    NVIC_ClearPendingIRQ(TIM1_UP_IRQn);
    NVIC_EnableIRQ(TIM1_UP_IRQn);

    TIM1->CR1 |= TIM_CR1_CEN;
}

void TIM1_UP_IRQHandler(void)
{
    if (TIM1->SR & TIM_SR_UIF)
    {
        counter = (counter + 1) % 10;
        display_set_pos(3, 60);
        PutChar('0' + counter);

        TIM1->SR &= ~TIM_SR_UIF;
        __asm volatile ("nop");
    }
}

int main(void)
{
    SPI1_Init();
    display_init();
    display_clear();

    display_set_pos(3, 60);
    PutChar('0' + counter);

    TIM1_Init();

    while (1)
    {
    }
}