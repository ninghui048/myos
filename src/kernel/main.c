// #include<onix/onix.h>
// #include<onix/types.h>
// #include<onix/io.h>
// #include<onix/string.h>
// #include<onix/console.h>
// #include<onix/stdarg.h>
// #include<onix/printk.h>
// #include<onix/assert.h>
// #include<onix/debug.h>
// #include<onix/global.h>
// #include<onix/task.h>
// #include<onix/interrupt.h>
// #include<onix/stdlib.h>
//参数传递从右向左压入栈中，最后一个cnt
// void test_args(int cnt,...)
// {
//     va_list args;//参数指针
//     va_start(args,cnt);//将args指针指向下一个参数的位置

//     int arg;
//     while(cnt--)
//     {
//         //从可变参数列表中取出下一个参数，并将其强制转换为指定类型
//         arg = va_arg(args,int); 
//     }
//     va_end(args);
// }



// char message[]="hello onix!!!\n";
// char buf[1024];


extern void console_init();
extern void gdt_init();
extern void interrupt_init();
extern void clock_init();
extern void hang();
extern void time_init();
extern void rtc_init();

void kernel_init()
{
    // int res;
    // res=strcmp(buf,message);
    // strcpy(buf,message);
    // res = strcmp(buf,message);
    // strcat(buf,message);
    // res = strcmp(buf,message);
    // res = strlen(message);
    // res = sizeof(message);

    // char *ptr = strchr(message,'o');
    // ptr = strrchr(message,'o');

    
    // memset(buf,0,sizeof(buf));
    // res =memcmp(buf,message,sizeof(message));
    // memcpy(buf,message,sizeof(message));
    // res = memcmp(buf,message,sizeof(message));
    // ptr = memchr(buf,'o',sizeof(message));
    
    // console_init();
    // u32 count = 30;
    // while(count--)
    // {
    //     console_write(message,sizeof(message)-1);
    // }
    // test_args(5,2,3,0x554,5,67);
    // int cnt = 30;
    // while(cnt--)
    // {
    //     printk("hello onix %#010x\n",cnt);
    // }

    //Debug
    // assert(3>5);
    // assert(6>9);
    // panic("ada");

    // BMB;
    // DEBUGK("DEBUG ONIX\n");

    // gdt_init();
    //任务切换
    // task_init();
   

    // asm volatile(
    //     "sti\n"   //开cpu中断
    //     "movl %eax,%eax\n"
    // );
    // u32 counter = 0;
    // while(true)
    // {
    //     DEBUGK("lopping in kernel init %d...\n",counter++);
    //     delay(100000000);
    // }
    console_init();
    gdt_init();
    interrupt_init();
    // task_init();
    // clock_init();
    time_init();
    rtc_init();


    asm volatile("sti");
    hang();
    
}
