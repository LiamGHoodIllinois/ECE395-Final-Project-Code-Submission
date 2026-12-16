#include "stm32f1xx.h"
#include "board.h"
#include "system_clock.h"

uint32_t SystemCoreClock = 8000000u;

void system_clock_init(void)
{
    uint32_t use_hse = 0u;

    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | 0x2u | FLASH_ACR_PRFTBE;

    RCC->CR |= RCC_CR_HSEON;
    for (uint32_t i = 0u; i < 200000u; i++) {
        if (RCC->CR & RCC_CR_HSERDY) {
            use_hse = 1u;
            break;
        }
    }
    if (!use_hse) {
        RCC->CR &= ~RCC_CR_HSEON;
    }

    RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2))
              | RCC_CFGR_HPRE_DIV1
              | RCC_CFGR_PPRE1_DIV2
              | RCC_CFGR_PPRE2_DIV1;

    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE
                   | RCC_CFGR_PLLMULL | RCC_CFGR_USBPRE);
    RCC->CFGR |= use_hse ? (RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9) : RCC_CFGR_PLLMULL16;

    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) {
    }

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }

    SystemCoreClock = use_hse ? 72000000u : 64000000u;
}
