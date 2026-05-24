#include "stm32f4xx.h"
#include "main.h"

/* SystemCoreClock is declared in system_stm32f4xx.h (CMSIS) */
uint32_t SystemCoreClock = 84000000UL;

/* ---- CMSIS required: called before main() by Reset_Handler ------------- */
void SystemInit(void)
{
    /* Enable FPU: set CP10 and CP11 to full access */
    SCB->CPACR |= ((3UL << 10 * 2) | (3UL << 11 * 2));

    /* Reset RCC to defaults (HSI on, PLL off, no prescalers) */
    RCC->CR   |=  0x00000001U;          /* HSION */
    RCC->CFGR  =  0x00000000U;
    RCC->CR   &= ~0xFEF6FFFEU;          /* HSEON, CSSON, PLLON off */
    RCC->PLLCFGR = 0x24003010U;         /* reset value */
    RCC->CR   &= ~0x01000000U;          /* HSEBYP off */
    RCC->CIR   =  0x00000000U;          /* disable all RCC interrupts */

    /* Vector table in FLASH at 0x08000000 */
    SCB->VTOR = FLASH_BASE;
}

/* ======================================================================== */
/* Configure system clock to 84 MHz using HSI (16 MHz) + PLL                */
/*   PLL_M=16  PLL_N=336  PLL_P=/4  PLL_Q=7                                  */
/*   SYSCLK = 16/16 * 336 / 4 = 84 MHz                                       */
/*   APB1   = 42 MHz  (div 2)                                                 */
/*   APB2   = 84 MHz  (div 1)                                                 */
/* ======================================================================== */
void SystemClock_Config(void)
{
    /* Flash: 2 wait states for 84 MHz @ 3.3 V, enable prefetch + caches */
    FLASH->ACR = FLASH_ACR_LATENCY_2WS |
                 FLASH_ACR_PRFTEN      |
                 FLASH_ACR_ICEN        |
                 FLASH_ACR_DCEN;

    /* Enable HSI and wait for ready */
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY));

    /* Configure PLL: source=HSI, M=16, N=336, P=4, Q=7 */
    RCC->PLLCFGR = (16U <<  0) |   /* PLLM = 16          */
                   (336U <<  6) |   /* PLLN = 336         */
                   (1U  << 16) |   /* PLLP = /4 (01b)    */
                   (0U  << 22) |   /* PLLSRC = HSI       */
                   (7U  << 24);    /* PLLQ = 7           */

    /* Enable PLL and wait */
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    /* AHB=/1  APB1=/2  APB2=/1 */
    RCC->CFGR = RCC_CFGR_HPRE_DIV1  |
                RCC_CFGR_PPRE1_DIV2 |
                RCC_CFGR_PPRE2_DIV1;

    /* Switch SYSCLK to PLL and wait */
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    SystemCoreClock = 84000000UL;
}

/* ======================================================================== */
/* GPIO: PA5 = LD2 output, PA2/PA3 = UART2 AF7                               */
/* ======================================================================== */
void GPIO_Init(void)
{
    /* Enable GPIOA clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    __DSB();

    /* PA5 — push-pull output, medium speed */
    GPIOA->MODER   = (GPIOA->MODER & ~(3U << (5 * 2))) | (1U << (5 * 2));
    GPIOA->OTYPER &= ~(1U << 5);
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(3U << (5 * 2))) | (1U << (5 * 2));
    GPIOA->PUPDR  &= ~(3U << (5 * 2));
    GPIOA->ODR    &= ~(1U << 5);   /* LED off at start */

    /* PA2 (TX) and PA3 (RX) — alternate function 7 */
    GPIOA->MODER   = (GPIOA->MODER
                       & ~((3U << (2 * 2)) | (3U << (3 * 2))))
                       |  ((2U << (2 * 2)) | (2U << (3 * 2)));  /* AF mode */
    GPIOA->OTYPER &= ~((1U << 2) | (1U << 3));
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR
                       & ~((3U << (2 * 2)) | (3U << (3 * 2))))
                       |  ((2U << (2 * 2)) | (2U << (3 * 2)));  /* fast */
    GPIOA->PUPDR   = (GPIOA->PUPDR
                       & ~((3U << (2 * 2)) | (3U << (3 * 2))))
                       |  ((1U << (3 * 2)));                     /* RX pull-up */
    /* AFRL: PA2→AF7, PA3→AF7 */
    GPIOA->AFR[0] = (GPIOA->AFR[0]
                      & ~((0xFU << (2 * 4)) | (0xFU << (3 * 4))))
                      |  ((7U  << (2 * 4)) | (7U  << (3 * 4)));
}

/* ======================================================================== */
/* USART2: 115200 8N1, APB1 = 42 MHz                                         */
/*   USARTDIV = 42 000 000 / (16 * 115200) = 22.786                          */
/*   Mantissa = 22 (0x16), Fraction = round(0.786*16) = 13 (0xD)             */
/*   BRR = 0x16D                                                              */
/* ======================================================================== */
void UART2_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    __DSB();

    USART2->CR1 = 0;                /* reset */
    USART2->BRR = 0x016DU;         /* 115200 @ APB1=42MHz */
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void UART2_WriteBytes(const uint8_t *data, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
    {
        while (!(USART2->SR & USART_SR_TXE));
        USART2->DR = data[i];
    }
    while (!(USART2->SR & USART_SR_TC));
}

void UART2_Print(const char *str)
{
    while (*str)
    {
        while (!(USART2->SR & USART_SR_TXE));
        USART2->DR = (uint8_t)*str++;
    }
    while (!(USART2->SR & USART_SR_TC));
}

/* ---- Required by CMSIS ------------------------------------------------- */
void SystemCoreClockUpdate(void)
{
    SystemCoreClock = 84000000UL;
}
