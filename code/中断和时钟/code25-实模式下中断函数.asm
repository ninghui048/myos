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

xchg bx,bx
; call interrupt;普通调用

; 注册中断向量表
;4个字节一个中断向量
; * 偏移地址 (ip)
; * 段地址 (cs)
; mov word [0x80*4],interrupt ;偏移地址下的中断函数地址
; mov word [0x80*4+2],0 ;段地址为0
; int 0x80;系统调用号
mov word [0x0*4],interrupt ;偏移地址下的中断函数地址
mov word [0x0*4+2],0 ;段地址为0


mov dx,0
mov ax,1
mov bx,0
div bx;dx:ax/bx

; mov si,booting
; call print
; xchg bx,bx
jmp $

interrupt:
    mov si ,string
    call print
    xchg bx,bx
    ; ret; 普通返回
    iret ;中断返回

; mov edi,0x1000;读取的目标内存
; mov ecx,2;起始扇区
; mov bl ,4;读取扇区数量

; call read_disk

; cmp word [0x1000],0x55aa
; jnz error
; ;0 表示代码段
; jmp 0:0x1002

;阻塞


; read_disk:
;     ;设置读写扇区数量
;     mov dx,0x1f2;
;     mov al,bl
;     out dx,al

;     inc dx;0x1f3
;     mov al,cl;起始扇区前8位
;     out dx,al

;     inc dx;0x1f4
;     shr ecx,8
;     mov al,cl;起始扇区中8位
;     out dx,al

;     inc dx;0x1f5
;     shr ecx,8
;     mov al,cl;起始扇区高8位
;     out dx,al

;     inc dx;0x1f6
;     shr ecx,8
;     and cl,0b1111;获取后四位

;     ;设置4=0(主盘) 5=1 6=1(LBA) 7=1 位
;     mov al,0b1110_0000;
;     or al,cl
;     out dx,al

;     inc dx;0x1f7
;     mov al,0x20;读硬盘
;     out dx,al

;     xor ecx,ecx
;     mov cl,bl;得到读取扇区的数量
;     .read:
;         push cx;保存cx
;         call .waits;等待数据准备完毕
;         call .reads;读取一个扇区
;         pop cx;恢复cx
;         loop .read
;     ret
;     .waits:
;         mov dx,0x1f7
;         .check:
;             in al,dx
;             ; nop
;             ; nop
;             ; nop
;             jmp $+2;直接跳转到下一行
;             jmp $+2;一点点延迟
;             jmp $+2
;             and al,0b1000_1000
;             cmp al,0b0000_1000;准备完毕不忙
;             jnz .check
;         ret
;     .reads:
;         mov dx,0x1f0;用于读写数据端口
;         mov cx,256;一个扇区256个字
;         .readw:
;             in ax,dx;
;             jmp $+2;直接跳转到下一行
;             jmp $+2;一点点延迟
;             jmp $+2
;             mov [edi],ax
;             add edi,2
;             loop .readw
;         ret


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
; booting:
;     db "Booting myos...",10,13,0;10:\n 13:\r 0:字符串结束
string:
    db ".",0;10:\n 13:\r 0:字符串结束

; error:
;     mov si,.msg
;     call print
;     hlt;让cpu停止
;     jmp $
;     .msg db "Booting Error!!!",10,13,0


times 510 - ($-$$) db 0
;dw 0xaa55
db 0x55,0xaa