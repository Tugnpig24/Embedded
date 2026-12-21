.syntax unified
.cpu cortex-m3
.thumb

.global g_pfnVectors
.global Reset_Handler

.section .isr_vector,"a",%progbits
g_pfnVectors:
    /* Cortex-M3 Core Exceptions (0..15) */
    .word _estack
    .word Reset_Handler
    .word Default_Handler           /* NMI */
    .word HardFault_Handler         /* HardFault */
    .word Default_Handler           /* MemManage */
    .word Default_Handler           /* BusFault */
    .word Default_Handler           /* UsageFault */
    .word 0
    .word 0
    .word 0
    .word 0
    .word SVC_Handler               /* 11: SVCall (Start First RTOS Task) */
    .word Default_Handler           /* 12: Debug Monitor */
    .word 0
    .word PendSV_Handler            /* 14: PendSV (RTOS Context Switch) */
    .word SysTick_Handler           /* 15: SysTick (RTOS 1ms Tick) */

    /* External Interrupts (IRQ 0..39) */
    .word Default_Handler           /*  0: WWDG */
    .word Default_Handler           /*  1: PVD */
    .word Default_Handler           /*  2: TAMPER */
    .word Default_Handler           /*  3: RTC */
    .word Default_Handler           /*  4: FLASH */
    .word Default_Handler           /*  5: RCC */
    .word EXTI0_IRQHandler          /*  6: EXTI0 (PA0 Wake Button) */
    .word Default_Handler           /*  7: EXTI1 */
    .word Default_Handler           /*  8: EXTI2 */
    .word Default_Handler           /*  9: EXTI3 */
    .word Default_Handler           /* 10: EXTI4 */
    .word Default_Handler           /* 11: DMA1_Channel1 */
    .word Default_Handler           /* 12: DMA1_Channel2 */
    .word DMA1_Channel3_IRQHandler  /* 13: DMA1_Channel3 (SPI1_TX LCD) */
    .word Default_Handler           /* 14: DMA1_Channel4 */
    .word Default_Handler           /* 15: DMA1_Channel5 */
    .word Default_Handler           /* 16: DMA1_Channel6 */
    .word Default_Handler           /* 17: DMA1_Channel7 */
    .word Default_Handler           /* 18: ADC1_2 */
    .word Default_Handler           /* 19: USB_HP_CAN_TX */
    .word Default_Handler           /* 20: USB_LP_CAN_RX0 */
    .word Default_Handler           /* 21: CAN_RX1 */
    .word Default_Handler           /* 22: CAN_SCE */
    .word Default_Handler           /* 23: EXTI9_5 */
    .word Default_Handler           /* 24: TIM1_BRK */
    .word Default_Handler           /* 25: TIM1_UP */
    .word Default_Handler           /* 26: TIM1_TRG_COM */
    .word Default_Handler           /* 27: TIM1_CC */
    .word Default_Handler           /* 28: TIM2 */
    .word Default_Handler           /* 29: TIM3 */
    .word TIM4_IRQHandler           /* 30: TIM4 (PWM đèn nền LCD bằng ngắt) */
    .word Default_Handler           /* 31: I2C1_EV */
    .word Default_Handler           /* 32: I2C1_ER */
    .word Default_Handler           /* 33: I2C2_EV */
    .word Default_Handler           /* 34: I2C2_ER */
    .word Default_Handler           /* 35: SPI1 */
    .word Default_Handler           /* 36: SPI2 */
    .word USART1_IRQHandler         /* 37: USART1 (SenseAir S8) */
    .word USART2_IRQHandler         /* 38: USART2 (Winsen ZH03B) */
    .word USART3_IRQHandler         /* 39: USART3 (ESP32 Gateway) */

.section .text.Reset_Handler
.type Reset_Handler, %function
Reset_Handler:
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_sidata
    movs r3, #0
    b LoopCopyDataInit

CopyDataInit:
    ldr r4, [r2, r3]
    str r4, [r0, r3]
    adds r3, r3, #4

LoopCopyDataInit:
    adds r4, r0, r3
    cmp r4, r1
    bcc CopyDataInit

    ldr r2, =_sbss
    ldr r4, =_ebss
    movs r3, #0
    b LoopFillZerobss

FillZerobss:
    str r3, [r2]
    adds r2, r2, #4

LoopFillZerobss:
    cmp r2, r4
    bcc FillZerobss

    bl main

LoopForever:
    b LoopForever

.section .text.Default_Handler,"ax",%progbits
Default_Handler:
    b Default_Handler

.weak HardFault_Handler
.thumb_set HardFault_Handler, Default_Handler

.weak EXTI0_IRQHandler
.thumb_set EXTI0_IRQHandler, Default_Handler

.weak DMA1_Channel3_IRQHandler
.thumb_set DMA1_Channel3_IRQHandler, Default_Handler

.weak TIM4_IRQHandler
.thumb_set TIM4_IRQHandler, Default_Handler

.weak USART1_IRQHandler
.thumb_set USART1_IRQHandler, Default_Handler

.weak USART2_IRQHandler
.thumb_set USART2_IRQHandler, Default_Handler

.weak USART3_IRQHandler
.thumb_set USART3_IRQHandler, Default_Handler
