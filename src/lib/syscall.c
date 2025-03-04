#include<onix/syscall.h>


static _inline u32 _syscall0(u32 nr)
{
    u32 _ret;
    asm volatile("int $0x80":"=a" (_ret):"a" (nr));
    return _ret;
}
static _inline u32 _syscall1(u32 nr,u32 arg)
{
    u32 _ret;
    asm volatile(
        "int $0x80\n"
        :"=a" (_ret)
        :"a"(nr),"b"(arg)
    );
    return _ret;
}


u32 test()
{
    return _syscall0(SYS_NR_TEST);
}
void yield()
{
    _syscall0(SYS_NR_YIELD);

}

void sleep(u32 ms)
{
    _syscall1(SYS_NR_SLEEP,ms);
}