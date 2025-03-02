[bits 32]

section .text
global inb;将inb导出
inb:
    push ebp;
    mov ebp,esp

    xor eax,eax;清空eax
    mov edx,[ebp + 8];port
    in al,dx;将端口号dx 的 8bit输入到ax
    
    jmp $+2;一点延迟
    jmp $+2;一点延迟
    jmp $+2;一点延迟

    leave;恢复栈帧
    ret

global outb
outb:
    push ebp;
    mov ebp,esp

    ;从右往左压入
    mov edx,[ebp + 8];port
    mov eax,[ebp + 12];value 

    out dx,al;将al中的8bit写入端口号dx输入到
    
    jmp $+2;一点延迟
    jmp $+2;一点延迟
    jmp $+2;一点延迟

    leave;恢复栈帧
    ret

global inw;将inw导出
inw:
    push ebp;
    mov ebp,esp

    xor eax,eax;清空eax
    mov edx,[ebp + 8];port

    in ax,dx;将端口号dx 的 8bit输入到ax
    jmp $+2;一点延迟
    jmp $+2;一点延迟
    jmp $+2;一点延迟

    leave;恢复栈帧
    ret

global outw
outw:
    push ebp;
    mov ebp,esp

    ;从右往左压入
    mov edx,[ebp + 8];port
    mov eax,[ebp + 12];value 

    out dx,ax;将al中的8bit写入端口号dx输入到
    
    jmp $+2;一点延迟
    jmp $+2;一点延迟
    jmp $+2;一点延迟

    leave;恢复栈帧
    ret