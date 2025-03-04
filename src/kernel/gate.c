#include<onix/interrupt.h>
#include<onix/assert.h>
#include<onix/debug.h>

#define LOGK(fmt,args...) DEBUGK(fmt,##args)
//一共64个系统调用号
#define SYSCALL_SIZE 64
//系统调用表
handler_t syscall_table[SYSCALL_SIZE];

//系统调用号检测 nr
void syscall_check(u32 nr)
{
    if(nr>=SYSCALL_SIZE)
    {
        panic("syscall nr error!!!");
    }
}
//默认系统调用
static void sys_default()
{
    panic("syscall not implemented !!!");
}

static u32 sys_test()
{
    LOGK("syscall test...\n");
    return 255;
}

void syscall_init()
{
    for (size_t i = 0; i < SYSCALL_SIZE; ++i)
    {
        syscall_table[i] = sys_default;
    }
    syscall_table[0] = sys_test;
    
}