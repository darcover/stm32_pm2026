#include <stdint.h>
#include "stm32f1xx.h"
#include "uart.h"

static void Clock_Init(void)
{
    uint32_t timeout = 100000U;

    RCC->CR |= RCC_CR_HSEON;
    while (((RCC->CR & RCC_CR_HSERDY) == 0U) && (timeout > 0U)) {
        timeout--;
    }

    if ((RCC->CR & RCC_CR_HSERDY) != 0U) {
        FLASH->ACR |= FLASH_ACR_PRFTBE;
        FLASH->ACR &= ~FLASH_ACR_LATENCY;
        FLASH->ACR |= FLASH_ACR_LATENCY_2;

        RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
        RCC->CFGR |= RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1;

        RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
        RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9;

        RCC->CR |= RCC_CR_PLLON;
        timeout = 100000U;
        while (((RCC->CR & RCC_CR_PLLRDY) == 0U) && (timeout > 0U)) {
            timeout--;
        }

        if ((RCC->CR & RCC_CR_PLLRDY) != 0U) {
            RCC->CFGR &= ~RCC_CFGR_SW;
            RCC->CFGR |= RCC_CFGR_SW_PLL;
            timeout = 100000U;
            while (((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) && (timeout > 0U)) {
                timeout--;
            }
        }
    }

    SystemCoreClockUpdate();
}

static int parse_int(const char **p, int32_t *out)
{
    while (**p == ' ' || **p == '\t') {
        (*p)++;
    }

    int sign = 1;
    if (**p == '-') {
        sign = -1;
        (*p)++;
    } else if (**p == '+') {
        (*p)++;
    }

    if (**p < '0' || **p > '9') {
        return 0;
    }

    int64_t val = 0;
    while (**p >= '0' && **p <= '9') {
        val = val * 10 + (**p - '0');
        (*p)++;
    }

    *out = (int32_t)(val * sign);
    return 1;
}

static void int64_to_str(int64_t val, char *buf)
{
    char tmp[24];
    int i = 0;
    int neg = 0;
    uint64_t uval;

    if (val == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }

    if (val < 0) {
        neg = 1;
        uval = (uint64_t)(-(val + 1)) + 1ULL;
    } else {
        uval = (uint64_t)val;
    }

    while (uval > 0ULL) {
        tmp[i++] = (char)('0' + (uval % 10ULL));
        uval /= 10ULL;
    }

    int pos = 0;
    if (neg) {
        buf[pos++] = '-';
    }
    while (i > 0) {
        buf[pos++] = tmp[--i];
    }
    buf[pos] = '\0';
}

int main(void)
{
    char line[64];
    char out[32];
    int32_t a;
    int32_t b;
    char op;
    int64_t res;

    Clock_Init();
    UART_Init();

    UART_WriteString("UART Calculator Ready (example: 12 + 34)\r\n");

    while (1) {
        UART_WriteString("> ");
        UART_ReadLine(line, sizeof(line));

        const char *p = line;
        if (!parse_int(&p, &a)) {
            UART_WriteString("Error: invalid expression\r\n");
            continue;
        }

        while (*p == ' ' || *p == '\t') {
            p++;
        }

        op = *p;
        if (op != '+' && op != '-' && op != '*' && op != '/') {
            UART_WriteString("Error: invalid operator\r\n");
            continue;
        }
        p++;

        if (!parse_int(&p, &b)) {
            UART_WriteString("Error: invalid expression\r\n");
            continue;
        }

        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p != '\0') {
            UART_WriteString("Error: invalid expression\r\n");
            continue;
        }

        if (op == '/' && b == 0) {
            UART_WriteString("Error: division by zero\r\n");
            continue;
        }

        switch (op) {
            case '+':
                res = (int64_t)a + (int64_t)b;
                break;
            case '-':
                res = (int64_t)a - (int64_t)b;
                break;
            case '*':
                res = (int64_t)a * (int64_t)b;
                break;
            case '/':
                res = (int64_t)a / (int64_t)b;
                break;
            default:
                continue;
        }

        int64_to_str(res, out);
        UART_WriteString("= ");
        UART_WriteString(out);
        UART_WriteString("\r\n");
    }
}