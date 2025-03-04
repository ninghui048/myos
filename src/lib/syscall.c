#include<onix/syscall.h>


static _inline u32 _syscall0(u32 nr)
{
    u32 __ret;
    asm volatile("int $0x80":"=a" (__ret):"a" (nr));
    return __ret;
}



u32 test()
{
    return _syscall0(SYS_NR_TEST);
}
void yield()
{
    _syscall0(SYS_NR_YIELD);

}