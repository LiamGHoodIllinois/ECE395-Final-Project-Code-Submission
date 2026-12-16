#ifndef STM32F1XX_H
#define STM32F1XX_H
#include <stdint.h>

typedef struct { volatile uint32_t CRL, CRH, IDR, ODR, BSRR, BRR, LCKR; } GPIO_TypeDef;
typedef struct { volatile uint32_t CR, CFGR, CIR, APB2RSTR, APB1RSTR, AHBENR, APB2ENR, APB1ENR, BDCR, CSR; } RCC_TypeDef;
typedef struct { volatile uint32_t ACR, KEYR, OPTKEYR, SR, CR, AR, RESERVED, OBR, WRPR; } FLASH_TypeDef;
typedef struct { volatile uint32_t CR1, CR2, SR, DR, CRCPR, RXCRCR, TXCRCR, I2SCFGR, I2SPR; } SPI_TypeDef;
typedef struct { volatile uint32_t EVCR, MAPR, EXTICR[4], RESERVED0, MAPR2; } AFIO_TypeDef;
typedef struct { volatile uint32_t CTRL, LOAD, VAL, CALIB; } SysTick_Type;

#define GPIOA    ((GPIO_TypeDef *)0x40010800UL)
#define GPIOB    ((GPIO_TypeDef *)0x40010C00UL)
#define GPIOC    ((GPIO_TypeDef *)0x40011000UL)
#define GPIOD    ((GPIO_TypeDef *)0x40011400UL)
#define AFIO     ((AFIO_TypeDef *)0x40010000UL)
#define SPI1     ((SPI_TypeDef *)0x40013000UL)
#define SPI2     ((SPI_TypeDef *)0x40003800UL)
#define RCC      ((RCC_TypeDef *)0x40021000UL)
#define FLASH    ((FLASH_TypeDef *)0x40022000UL)
#define SysTick  ((SysTick_Type *)0xE000E010UL)

#define FLASH_ACR_LATENCY            (0x7UL << 0)
#define FLASH_ACR_PRFTBE             (1UL << 4)

#define RCC_CR_HSION                 (1UL << 0)
#define RCC_CR_HSIRDY                (1UL << 1)
#define RCC_CR_HSEON                 (1UL << 16)
#define RCC_CR_HSERDY                (1UL << 17)
#define RCC_CR_PLLON                 (1UL << 24)
#define RCC_CR_PLLRDY                (1UL << 25)

#define RCC_CFGR_SW                  (0x3UL << 0)
#define RCC_CFGR_SW_HSI              (0x0UL << 0)
#define RCC_CFGR_SW_PLL              (0x2UL << 0)
#define RCC_CFGR_SWS                 (0x3UL << 2)
#define RCC_CFGR_SWS_HSI             (0x0UL << 2)
#define RCC_CFGR_SWS_PLL             (0x2UL << 2)
#define RCC_CFGR_HPRE                (0xFUL << 4)
#define RCC_CFGR_HPRE_DIV1           (0x0UL << 4)
#define RCC_CFGR_PPRE1               (0x7UL << 8)
#define RCC_CFGR_PPRE1_DIV2          (0x4UL << 8)
#define RCC_CFGR_PPRE2               (0x7UL << 11)
#define RCC_CFGR_PPRE2_DIV1          (0x0UL << 11)
#define RCC_CFGR_PLLSRC              (1UL << 16)
#define RCC_CFGR_PLLXTPRE            (1UL << 17)
#define RCC_CFGR_PLLMULL             (0xFUL << 18)
#define RCC_CFGR_PLLMULL9            (0x7UL << 18)
#define RCC_CFGR_PLLMULL16           (0xEUL << 18)
#define RCC_CFGR_USBPRE              (1UL << 22)

#define RCC_APB2ENR_AFIOEN           (1UL << 0)
#define RCC_APB2ENR_IOPAEN           (1UL << 2)
#define RCC_APB2ENR_IOPBEN           (1UL << 3)
#define RCC_APB2ENR_SPI1EN           (1UL << 12)
#define RCC_APB1ENR_SPI2EN           (1UL << 14)

#define AFIO_MAPR_SWJ_CFG_Msk        (0x7UL << 24)
#define AFIO_MAPR_SWJ_CFG_JTAGDISABLE (0x2UL << 24)

#define SPI_CR1_CPHA                 (1UL << 0)
#define SPI_CR1_CPOL                 (1UL << 1)
#define SPI_CR1_MSTR                 (1UL << 2)
#define SPI_CR1_SPE                  (1UL << 6)
#define SPI_CR1_SSI                  (1UL << 8)
#define SPI_CR1_SSM                  (1UL << 9)
#define SPI_SR_RXNE                  (1UL << 0)
#define SPI_SR_TXE                   (1UL << 1)
#define SPI_SR_BSY                   (1UL << 7)

#define SysTick_CTRL_ENABLE_Msk      (1UL << 0)
#define SysTick_CTRL_TICKINT_Msk     (1UL << 1)
#define SysTick_CTRL_CLKSOURCE_Msk   (1UL << 2)
#define SysTick_CTRL_COUNTFLAG_Msk   (1UL << 16)

#endif
