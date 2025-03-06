#include<onix/interrupt.h>
#include<onix/syscall.h>
#include<onix/debug.h>
#include<onix/printk.h>
#include<onix/task.h>
#include<onix/stdio.h>
#include<onix/arena.h>
#include<onix/stdlib.h>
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
    int status;
    while (true)
    {
        // test();
        // printf("init thread %d %d %d...\n",getpid(),getppid(),counter++);
        
        // pid_t pid = fork();

        // if(pid)
        // {
        //     printf("fork after parent %d %d %d...\n",pid,getpid(),getppid());
        //     // sleep(1000);
        //     pid_t child = waitpid(pid,&status);
        //     printf("wait pid %d status %d %d\n",child,status,time());
        // }
        // else{
        //     printf("fork after child %d %d %d...\n",pid,getpid(),getppid());
        //     // sleep(1000);
        //     exit(0);
        // }
        sleep(1000);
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
    test();
    // LOGK("test finished of task %d\n",getpid());
    while (true)
    {
        // printf("test thread %d %d %d...\n",getpid(),getppid(),counter++);
        // LOGK("test task %d...\n",counter++);
        // BMB;
        sleep(10);
    }
    
}