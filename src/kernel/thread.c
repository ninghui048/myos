#include<onix/interrupt.h>
#include<onix/syscall.h>
#include<onix/debug.h>
#include<onix/printk.h>
#include<onix/task.h>
#include<onix/stdio.h>
#include<onix/arena.h>

// #include<onix/unistd.h>


#define LOGK(fmt,args...) DEBUGK(fmt,##args)

void idle_thread()
{
    set_interrupt_state(true);
    u32 counter = 0;
    while (true)
    {
        // LOGK("idle task... %d\n",counter++);
        asm volatile(
            "sti\n"//开中断
            "hlt\n"//关闭CPU，进入暂停状态，等外中断的到来
        );
        yield();//主动放弃执行权，调度执行其他任务
    }
}



static void user_init_thread()
{
    u32 counter = 0;
    char ch;
    while (true)
    {
        // test();
        char *ptr = (char *) 0x900000;
        brk(ptr);
        ptr-=0x1000;
        ptr[3] = 0xff;
        BMB;
        brk((char*)0x800000);
        sleep(10000);
        // printf("task is in user mode %d\n",counter++);
        // printk("task is in user mode %d\n",counter++);
    }
    
}

extern u32 keyboard_read(char *buf,u32 count);
void init_thread()
{
    char temp[100];//为了栈顶有足够的空间
    task_to_user_mode(user_init_thread);
}

void test_thread()
{
    set_interrupt_state(true);
    u32 counter = 0;
    while (true)
    {
        // LOGK("test task %d... \n",counter++);
        // void *ptr = kmalloc(1200);
        // LOGK("kmalloc 0x%p...\n",ptr);
        // kfree(ptr);

        // ptr = kmalloc(1024);
        // LOGK("kmalloc 0x%p...\n",ptr);
        // kfree(ptr);
        
        // ptr = kmalloc(54);
        // LOGK("kmalloc 0x%p...\n",ptr);
        // kfree(ptr);
        // LOGK("test task %d...\n",counter++);
        // BMB;
        sleep(2000);
    }
    
}