#ifndef MCUCONF_H
#define MCUCONF_H

#define RP2350_MCUCONF

/*
 * HAL driver system settings.
 */
#define RP_NO_INIT                          FALSE
#define RP_CORE1_START                      FALSE
#define RP_CORE1_VECTORS_TABLE              _vectors
#define RP_CORE1_ENTRY_POINT                _crt0_c1_entry
#define RP_CORE1_STACK_END                  __c1_main_stack_end__

/*
 * Boot clock settings: 200 MHz (12 MHz * 100 / 3 / 2) at 1.15 V with the
 * flash at 100 MHz, above the rated 150 MHz. The flash timing is the one
 * characterized on a W25Q32JV board, another board may need its own.
 */
#define RP_PLL_SYS_VCO_FREQ                 1200000000U
#define RP_PLL_SYS_POSTDIV1                 3U
#define RP_PLL_SYS_POSTDIV2                 2U
#define RP_ALLOW_OVERCLOCK                  TRUE
#define RP_VREG_MV                          1150
#define RP_QMI_CLKDIV                       2
#define RP_QMI_RXDELAY                      3

/*
 * IRQ system settings.
 */
#define RP_IRQ_SYSTICK_PRIORITY             2
#define RP_IRQ_TIMER0_ALARM0_PRIORITY       2
#define RP_IRQ_TIMER0_ALARM1_PRIORITY       2
#define RP_IRQ_TIMER0_ALARM2_PRIORITY       2
#define RP_IRQ_TIMER0_ALARM3_PRIORITY       2
#define RP_IRQ_UART0_PRIORITY               3
#define RP_IRQ_UART1_PRIORITY               3
#define RP_IRQ_SPI0_PRIORITY                2
#define RP_IRQ_SPI1_PRIORITY                2

/*
 * SIO driver system settings.
 */
#define RP_SIO_USE_UART0                    TRUE
#define RP_SIO_USE_UART1                    FALSE

/*
 * SPI driver system settings.
 */
#define RP_SPI_USE_SPI0                     FALSE
#define RP_SPI_USE_SPI1                     FALSE

#endif /* MCUCONF_H */
