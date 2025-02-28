[org 0x7c00]

;设置屏幕为文本模式，清除屏幕
mov ax,3
int 0x10

;初始化段寄存器
mov ax,0
mov ds,ax
mov es,ax
mov ss,ax
mov sp, 0x7c00


mov si,booting
call print

xchg bx,bx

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
booting:
    db "Booting myos...",10,13,0;10:\n 13:\r 0:字符串结束


times 510 - ($-$$) db 0
;dw 0xaa55
db 0x55,0xaa