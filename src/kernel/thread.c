#include<onix/interrupt.h>
#include<onix/syscall.h>
#include<onix/debug.h>
#include<onix/printk.h>
#include<onix/task.h>
#include<onix/stdio.h>
#include<onix/arena.h>
#include<onix/stdlib.h>
#include<onix/fs.h>
#include<onix/string.h>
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


extern void osh_main();

static void user_init_thread()
{
   
    while (true)
    {
        u32 status;
        pid_t pid = fork();
        if(pid)
        {
            pid_t child = waitpid(pid,&status);
            printf("wait pid %d status %d %d\n",child,status,time());
        }
        else{
            osh_main();
        }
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
    // test();
    while (true)
    {
        sleep(10);
    }
    
}