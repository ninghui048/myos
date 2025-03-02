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

    jmp prepare_protected_mode



prepare_protected_mode:
    xchg bx,bx

    cli;关闭中断，不允许中断发生
    ;打开A20线
    
    in al,0x92;将0x92端口的第一位 置为1
    or al,0b10
    out 0x92,al;写回去

    ;用GDT指针加载lgdt
    lgdt [gdt_ptr]
    ;打开保护模式，将cr0第0位置为1
    mov eax,cr0
    or eax , 1
    mov cr0,eax
    ;跳转
    ;代码段选择子设置到cs里
    ;
    ;也是为了清空流水线
    ;跳转32为内存 4G
    ;用跳转刷新缓存
    jmp dword code_selector:protect_mode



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


;BIOS会在加电自检过程中进入保护模式,修改数据



[bits 32]
protect_mode:
    ;初始化段寄存器
    mov ax,data_selector
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov fs,ax
    mov gs,ax
    ;数据段栈顶设置为0x10000
    mov esp,0x10000

    mov byte [0xb8000],'P'

    mov byte [0x200000],'P'

xchg bx,bx
jmp $

code_selector equ (1<<3)
data_selector equ (2<<3)

;内存开始位置
memory_base equ 0
;内存界限4G/4K -1
memory_limit equ (1024*1024*1024*4)/(1024*4)-1

gdt_ptr:
    dw (gdt_end-gdt_base) -1
    dd gdt_base
gdt_base:
    dd 0,0;NULL描述符
gdt_code:
    dw memory_limit& 0xffff;段界限0~15
    dw memory_base & 0xffff;基地址0~16
    db (memory_base>>16) & 0xff
    ;存在dpl=0 s 代码，非亦从，可读,没有被访问
    db 0b1001_1010
    ;4k 不是64位 
    db 0b1100_0000 | (memory_limit>>16) &0xf
    db (memory_base>>24)&0xff
gdt_data:
    dw memory_limit& 0xffff;段界限0~15
    dw memory_base & 0xffff;基地址0~16
    db (memory_base>>16) & 0xff
    
    db 0b1001_0010
    ;4k 不是64位 
    db 0b1100_0000 | (memory_limit>>16) &0xf
    db (memory_base>>24)&0xff
gdt_end:

ards_count:
    dw 0
ards_buffer: