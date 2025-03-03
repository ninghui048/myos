#include<onix/debug.h>
#define LOGK(fmt,args...) DEBUGK(fmt,##args)
extern void memory_map_init();
extern void mapping_init();
extern void interrupt_init();
extern void clock_init();
extern void time_init();
extern void rtc_init();
extern void hang();

extern void gdt_init();
extern void set_alarm();

extern void memory_test();
extern void bitmap_tests();


void kernel_init()
{
    memory_map_init();
    mapping_init();
    interrupt_init();
    // clock_init();
    // time_init();
    // rtc_init();
    memory_test();
    // bitmap_tests();
    //task_init

    // asm volatile("sti");
    hang();
    
}
