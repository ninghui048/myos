[org 0x1000]

dw 0x55aa;魔术，用于判断错误


mov si,loading
call print
xchg bx,bx

detect_memory:
    ; 第一次调用置零
    xor ebx,ebx;清零

    ;ES:DI 结构体缓存的位置
    mov ax,0
    mov es,ax
    mov di,ards_buffer;要存储的位置

    ;edx固定为标签标记
    mov edx,0x534d4150

.next:
    ;子功能号
    mov eax,0xe820
    ;ards 结构的大小 字节
    mov ecx,20
    int 0x15;调用0x15中断

    jc error;CF位不是零，就出错了
    ;没有出错

    add di,cx;让缓存指针指到下一个内存位置
    inc word [ards_count];count+1

    cmp ebx,0; ebx==0说明检测结束
    jnz .next;不为零继续检测

    mov si,detecting
    call print

    xchg bx,bx

    ;数量
    mov ecx,[ards_count]
    ;结构体指针
    mov si,0
.show:
    mov eax, [si+ ards_buffer]
    mov ebx,[si+ards_buffer+8]
    mov edx,[si+ards_buffer+16]
    add si ,20
    xchg bx,bx
    loop .show;默认ecx判断循环次数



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
error:
    mov si,.msg
    call print
    hlt;让cpu停止
    jmp $
    .msg db "Loading Error!!!",10,13,0


loading:
    db "Loading myos...",10,13,0;10:\n 13:\r 0:字符串结束
detecting:
    db "Detecting Memory Success...",10,13,0;10:\n 13:\r 0:字符串结束


ards_count:
    dw 0
ards_buffer: