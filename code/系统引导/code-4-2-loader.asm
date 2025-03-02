[org 0x1000]

dw 0x55aa;魔术，用于判断错误

xchg bx,bx
mov si,loading
call print

jmp $


print:
    mov ah,0x0e
;打印一个字符
.next:
    mov al,[si]
    cmp al,0
    jz .done; al = 0
    int 0x10
    inc si
    jmp .next
.done:
    ret
loading:
    db "Loading myos...",10,13,0;10:\n 13:\r 0:字符串结束
