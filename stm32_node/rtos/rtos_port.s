.syntax unified
.cpu cortex-m3
.thumb

.global SVC_Handler
.global PendSV_Handler
.global rtos_svc_start

.extern g_current_tcb
.extern rtos_select_next_task

.section .text.rtos_svc_start
.type rtos_svc_start, %function
.thumb_func
rtos_svc_start:
    cpsie i
    svc 0
1:  b 1b

/* Khởi chạy Task đầu tiên ở Thread Mode với Process Stack Pointer (PSP) */
.section .text.SVC_Handler
.type SVC_Handler, %function
.thumb_func
SVC_Handler:
    ldr r1, =g_current_tcb
    ldr r2, [r1]
    ldr r0, [r2]                /* r0 = g_current_tcb->sp */
    ldmia r0!, {r4-r11}         /* Pop R4-R11 */
    msr psp, r0                 /* Nạp PSP cho Task đầu tiên */
    movs r0, #0
    msr basepri, r0
    ldr r0, =0xFFFFFFFD         /* EXC_RETURN: Thread Mode, dùng PSP */
    bx r0

/* Chuyển ngữ cảnh Preemptive giữa các Task */
.section .text.PendSV_Handler
.type PendSV_Handler, %function
.thumb_func
PendSV_Handler:
    cpsid i
    mrs r0, psp
    stmdb r0!, {r4-r11}         /* Push R4-R11 vào PSP của Task hiện tại */

    ldr r1, =g_current_tcb
    ldr r2, [r1]
    str r0, [r2]                /* g_current_tcb->sp = r0 */

    push {r1, lr}
    bl rtos_select_next_task    /* Chọn Task READY có độ ưu tiên cao nhất */
    pop {r1, lr}

    ldr r2, [r1]                /* r2 = g_current_tcb mới */
    ldr r0, [r2]                /* r0 = g_current_tcb->sp */
    ldmia r0!, {r4-r11}         /* Pop R4-R11 của Task mới */
    msr psp, r0
    cpsie i
    bx lr
