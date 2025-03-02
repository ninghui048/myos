[bits 32]
extern exit
test:

    ret
global main
main:
    ; push 5
    ; push eax
    ; push ebx
    ; push ecx
    ; push 0;传递参数

    ; pop ebx
    ; pop ecx

    ; pusha
    ; popa
    call test

    
    call exit
