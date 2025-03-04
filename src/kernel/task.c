#include<onix/task.h>
#include<onix/printk.h>
#include<onix/debug.h>
#include<onix/memory.h>
#include<onix/assert.h>
#include<onix/interrupt.h>
#include<onix/string.h>
#include<onix/bitmap.h>
#include<onix/syscall.h>
#include<onix/list.h>
//内核虚拟内存位图地址
extern bitmap_t kernel_map;
extern void task_switch(task_t *next);

//任务数量
#define NR_TASKS 64

static task_t *task_table[NR_TASKS];//任务表
static list_t block_list;           //阻塞队列


//从task_table里获得一个空闲的任务
static task_t * get_free_task()
{
    for (size_t i = 0; i < NR_TASKS; ++i)
    {
        if(task_table[i]==NULL)
        {
            //分配一页内存，一页内存一个任务
            task_table[i] = (task_t *) alloc_kpage(1);//free page
            return task_table[i];
        }
    }
    panic("No more tasks");
}
//从任务数组中查找某种状态的任务，自己除外
//原子操作
//选择哪个进程切换
static task_t *task_search(task_state_t state)
{
    assert(!get_interrupt_state());
    task_t * task = NULL;
    task_t * current = running_task();

    for (size_t i = 0; i < NR_TASKS; i++)
    {
        task_t * ptr = task_table[i];
        if(ptr==NULL)
            continue;
        if (ptr->state != state)
            continue;
        if(current==ptr)
            continue;
        //时间片大优先级高？task->ticks<ptr->ticks
        //优先级一样，选择最晚执行的哪个 避免进程饥饿
        if(task==NULL||task->ticks<ptr->ticks||ptr->jiffies < task->jiffies)
            task = ptr;
    }
    return task;
    
}

void task_yield()
{
    schedule();
}

//任务阻塞
void task_block(task_t * task,list_t *blist,task_state_t state)
{
    assert(!get_interrupt_state()); //不可中断
    assert(task->node.next == NULL);
    assert(task->node.prev == NULL);
    if (blist==NULL)
    {
        blist = &block_list;
    }
    list_push(blist,&task->node);

    assert(state!=TASK_READY && state!=TASK_WAITING);
    task->state = state;
    
    task_t * current = running_task();
    if(current == task)
    {
        schedule();
    }
}

//解除任务阻塞
void task_unblock(task_t * task)
{
    assert(!get_interrupt_state());
    
    list_remove(&task->node);

    assert(task->node.next==NULL);
    assert(task->node.prev==NULL);

    task->state = TASK_READY;
}



//把PCB放在内核栈的开头
task_t * running_task()
{
    asm volatile(
        "movl %esp,%eax\n"
        "andl $0xfffff000,%eax\n"
    );
}

void schedule()
{
    assert(!get_interrupt_state());//不可中断
    task_t *current = running_task();
    //找到就绪进程
    task_t *next = task_search(TASK_READY);
    
    assert(next != NULL);
    assert(next->magic == ONIX_MAGIC);
    //运行态切换时转化位就绪态
    if(current->state == TASK_RUNNING)
    {
        current->state = TASK_READY;
    }

    if(!current->ticks)
    {
        current->ticks = current->priority;
    }
    //下一任务修改位运行态
    next->state = TASK_RUNNING;
    if(next==current)
        return;
    task_switch(next);
}

static task_t *task_create(target_t target,const char * name, u32 priority,u32 uid)
{
    task_t * task = get_free_task();
    memset(task,0,PAGE_SIZE);

    //得到栈的末尾
    u32 stack = (u32)task + PAGE_SIZE;

    stack -= sizeof(task_frame_t);
    task_frame_t * frame = (task_frame_t *) stack;
    frame->ebx = 0x11111111;
    frame->esi = 0x22222222;
    frame->edi = 0x33333333;
    frame->ebp = 0x44444444;
    frame->eip = (void *)target;
    //又可能缓冲区溢出
    strcpy((char *)task->name,name);
    task->stack = (u32 * )stack;
    task->priority = priority;
    task->ticks = task->priority;
    task->jiffies = 0;
    task->state = TASK_READY;
    task->uid = uid;
    task->vmap = &kernel_map;
    //公用了一个页表，算是线程
    task->ped = KERNEL_PAGE_DIR;
    //避免栈写到PCB里，设置一个界限可以比较的值
    //检测栈溢出
    task->magic = ONIX_MAGIC;
    return task;
}


static void task_setup()
{
    //f000
    task_t * task = running_task();
    task->magic = ONIX_MAGIC;
    task->ticks = 1;//实现第一次调度

    memset(task_table,0,sizeof(task_table));
}
u32 thread_a()
{
    //开中断
    set_interrupt_state(true);
    while (true)
    {
        printk("A");
        test();
    }
}
u32 thread_b()
{
    set_interrupt_state(true);
    while (true)
    {
        printk("B");
        test();
    }
}

u32 thread_c()
{
    set_interrupt_state(true);
    while (true)
    {
        printk("C");
        test();
        // yield();
    }
}

void task_init()
{
    list_init(&block_list);
    task_setup();
    task_create(thread_a,"a",5,KERNEL_USER);
    task_create(thread_b,"b",5,KERNEL_USER);
    // task_create(thread_c,"c",5,KERNEL_USER);  报错，找不到下一个任务来执行 ，因此产生了闲逛进程
}

// #define PAGE_SIZE 0x1000

// task_t *a = (task_t * )0x1000;
// task_t *b = (task_t * )0x2000;

// extern void task_switch(task_t *next);

// task_t *running_task()
// {
//     asm volatile(
//         "movl %esp,%eax\n"
//         "andl $0xfffff000,%eax\n"
//     );
// }



// u32 _ofp thread_a()
// {
//     //默认回来中断是关着的，因为中断门那里将IF位置为0
//     //打开中断
//     asm volatile("sti\n");
//     while(true)
//     {
//         printk("A");
//     }
// }
// u32 _ofp thread_b()
// {
//     asm volatile("sti\n");
//     while(true)
//     {
//         printk("B");
//     }
// }



// void task_init()
// {
//     task_create(a,thread_a);
//     task_create(b,thread_b);
//     schedule();
// }