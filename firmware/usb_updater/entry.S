// SPDX-License-Identifier: MIT
// Entered from the 48 MHz application in machine mode, with interrupts masked.
.section .init,"ax",@progbits
.globl updater_entry
.option push
.option norelax
.balign 4
updater_entry:
    j init_updater
    .org 20 * 4
    .word EXTI7_0_IRQHandler
init_updater:
    la sp, _eusrstack
    la gp, __global_pointer$
    la t0, updater_entry
    ori t0, t0, 3
    csrw mtvec, t0
    // The USB transport also uses fixed communication buffers in this RAM.
    li t0, 0x20000000
1:  sw zero, 0(t0)
    addi t0, t0, 4
    bltu t0, sp, 1b
    li t0, 0x1880
    csrw mstatus, t0
    la t0, main
    csrw mepc, t0
    mret
.option pop
