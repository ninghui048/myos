#include<onix/debug.h>
#include<onix/interrupt.h>
#define LOGK(fmt,args...) DEBUGK(fmt,##args)
extern void memory_map_init();
extern void mapping_init();
extern void interrupt_init();
extern void clock_init();
extern void time_init();
extern void rtc_init();
extern void task_init();
extern void hang();
extern void syscall_init();
extern void list_test();
// extern void gdt_init();
// extern void set_alarm();
// extern void memory_test();
// extern void bitmap_tests();
void intr_test()
{
    bool intr = interrupt_disable();
    //do something
    set_interrupt_state(intr);
}

void kernel_init()
{
    memory_map_init();
    mapping_init();
    interrupt_init();
    clock_init();
    // time_init();
    // rtc_init();
    // memory_test();
    // bitmap_tests();

    //栈顶在0x10000
    task_init();

    syscall_init();
    list_test();
    // set_interrupt_state(true);
   
    
}
