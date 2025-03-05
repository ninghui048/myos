#include<onix/io.h>
#include<onix/interrupt.h>
#include<onix/assert.h>
#include<onix/debug.h>
#include<onix/clock.h>
#include<onix/task.h>
//计数器0
#define PIT_CHAN0_REG 0x40
//计数器2
#define PIT_CHAN2_REG 0x42
#define PIT_CTRL_REG 0x43
//中断频率100hz
#define HZ 100
#define OSCILLATOR 1193182
#define CLOCK_COUNTER (OSCILLATOR/HZ)
#define JIFFY (1000/HZ)


#define SPEAKER_REG 0X61
#define BEEP_HZ 440
#define BEEP_COUNTER (OSCILLATOR / BEEP_HZ)



//全局时间片数量
u32 volatile jiffies = 0;
//一个时间片的毫秒值
u32 jiffy = JIFFY;


u32 volatile beeping = 0;

void start_beep()
{
    if(!beeping)
    {
        //计数器2有效，扬声器数据有效
        outb(SPEAKER_REG,inb(SPEAKER_REG)|0b11);
    }
    beeping = jiffies + 5;
}

void stop_beep()
{
    if(beeping && jiffies > beeping)
    {
        //最后两位置为0,0b1111_1100
        outb(SPEAKER_REG,inb(SPEAKER_REG)&0xfc);
        beeping = 0;
    }
}

extern void task_wakeup();

//中断门，自动关中断
void clock_handler(int vector)
{
    assert(vector==0x20);
    send_eoi(vector);  //发送中断处理结束
    stop_beep();  //检测并停止蜂鸣器
    task_wakeup();//唤醒睡眠结束的任务

    jiffies++;
    //创建PCB
    task_t * task = running_task();
    //栈没有溢出
    assert(task->magic == ONIX_MAGIC);
    task->jiffies = jiffies;
    task->ticks--;//时间片--
    if(!task->ticks)
    {
       
        schedule();
    }


    // stop_beep();
}
extern u32 startup_time;

time_t sys_time()
{
    return startup_time + (jiffies * JIFFY)/1000;
}




//初始化计数器
void pit_init()
{
    //配置计数器0时钟
    //00:0号计数器 11:先读写低后读写高 010:模式2 0:二进制计数 
    outb(PIT_CTRL_REG,0b00110100);
    //低字节
    outb(PIT_CHAN0_REG,CLOCK_COUNTER&0xff);
    //高字节
    outb(PIT_CHAN0_REG,(CLOCK_COUNTER>>8)&0xff);

    //配置计数器2蜂鸣器
    //10:计数器2 11:先读写低后读写高，011:模式3方波模式 0:二进制计数 
    outb(PIT_CTRL_REG,0b10110110);
    outb(PIT_CHAN2_REG,(u8)BEEP_COUNTER);
    outb(PIT_CHAN2_REG,(u8)(BEEP_COUNTER>>8));

}

void clock_init()
{
    /*先初始化计数器，
    再将时钟处理函数赋值到handler_table中，
    再将时钟中断的屏蔽字置为0打开中断 */
    pit_init();
    set_interrupt_handler(IRQ_CLOCK,clock_handler);
    set_interrupt_mask(IRQ_CLOCK,true);
}