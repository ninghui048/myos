[bits 32]


section .text
extern printk
;默认中断处理函数具体实现
global interrupt_handler
interrupt_handler:

    xchg bx,bx

    push message
    call printk
    add esp,4 ;恢复栈
    xchg bx,bx
    iret

message:
    db "default interrupt",10,0