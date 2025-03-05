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
#include<onix/global.h>
#include<onix/arena.h>

//任务数量
#define NR_TASKS 64
extern u32 volatile jiffies;
extern u32 jiffy;

//内核虚拟内存位图地址
extern bitmap_t kernel_map;
extern tss_t tss;

extern void task_switch(task_t *next);

static task_t *task_table[NR_TASKS];//任务表
static list_t block_list;           //阻塞队列
static list_t sleep_list;           //睡眠队列


static task_t *idle_task;           //闲逛任务

//从task_table里获得一个空闲的任务
static task_t * get_free_task()
{
    for (size_t i = 0; i < NR_TASKS; ++i)
    {
        if(task_table[i]==NULL)
        {
            task_t * task = (task_t * )alloc_kpage(1);//free page
            memset(task,0,PAGE_SIZE);
            task->pid = i;
            //分配一页内存，一页内存一个任务
            task_table[i] = task;
            return task;
        }
    }
    panic("No more tasks");
}
//获取进程ID
pid_t sys_getpid()
{
    task_t * task = running_task();
    return task->pid;
}
//获取父进程 ID
pid_t sys_getppid()
{
    task_t * task = running_task();
    return task->ppid;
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
    if (task == NULL &&state==TASK_READY)
    {
        task = idle_task;
    }


    return task;
    
}
//进行任务调度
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

    assert(state!=TASK_READY && state!=TASK_RUNNING);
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

void task_sleep(u32 ms)
{
    assert(!get_interrupt_state());//不可中断

    u32 ticks = ms / jiffy;     //需要睡眠的时间片数量
    ticks = ticks >0 ? ticks :1;//至少休眠1一个时间片

    //记录全局时间片，在那个时刻需要唤醒任务
    task_t *current = running_task();
    current->ticks = jiffies + ticks;

    //从睡眠链表找到比道歉任务唤醒时间点更晚的任务,进行插入排序
    list_t * list = &sleep_list;
    list_node_t *anchor = &list->tail;

    for(list_node_t*ptr = list->head.next;ptr!=&list->tail;ptr=ptr->next)
    {
        task_t * task = element_entry(task_t,node,ptr);
        if(task->ticks>current->ticks)
        {
            anchor = ptr;
            break;
        }
    }
    //没有被阻塞才可以睡眠
    assert(current->node.next == NULL);
    assert(current->node.prev == NULL);
    //插入链表
    list_insert_before(anchor,&current->node);
    //阻塞状态是睡眠
    current->state = TASK_SLEEPING;
    //调度其他任务
    schedule();
}

void task_wakeup()
{
    assert(!get_interrupt_state());//不可中断

    //从睡眠链表中找到ticks小于等于jiffies的任务，恢复执行
    list_t *list = &sleep_list;
    for (list_node_t *ptr = list->head.next; ptr != &list->tail; )
    {
        task_t *task = element_entry(task_t,node,ptr);
        if (task->ticks > jiffies)
        {
            break;
        }
        //unblock会将指针清空，在unblock之前执行
        ptr = ptr->next;

        task->ticks = 0;
        task_unblock(task);
    }

}

//激活任务
void task_activate(task_t *task)
{
    assert(task->magic==ONIX_MAGIC);

    //将页表切换
    if(task->pde!=get_cr3())
    {
        set_cr3(task->pde);
    }
    if (task->uid !=KERNEL_USER)
    {
        tss.esp0 = (u32)task + PAGE_SIZE;
    }
    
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

    task_activate(next);
    task_switch(next);
}

static task_t *task_create(target_t target,const char * name, u32 priority,u32 uid)
{
    task_t * task = get_free_task();
    // memset(task,0,PAGE_SIZE);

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
    task->pde = KERNEL_PAGE_DIR;
    //避免栈写到PCB里，设置一个界限可以比较的值
    //检测栈溢出
    task->magic = ONIX_MAGIC;
    return task;
}

//调用该函数的地方不能有任何局部变量
//调用前栈顶需要准备足够空间
void task_to_user_mode(target_t target)
{
    task_t * task = running_task();
    //创建用户进程虚拟内存位图
    task->vmap = kmalloc(sizeof(bitmap_t)); //todo kfree
    void *buf = (void*)alloc_kpage(1);      //todo free_kpage
    bitmap_init(task->vmap,buf,PAGE_SIZE,KERNEL_MEMORY_SIZE/PAGE_SIZE);

    //创建用户进程页表
    task->pde = (u32)copy_pde();
    set_cr3(task->pde);

    //内核栈最高地址
    u32 addr = (u32)task + PAGE_SIZE;
    //减去栈帧的大小，得到iframe的起始地址，指针
    addr -= sizeof(intr_frame_t);

    intr_frame_t * iframe = (intr_frame_t*)(addr);
    
    iframe->vector = 0x20;
    iframe->edi = 1;
    iframe->esi = 2;
    iframe->ebp = 3;
    iframe->esp_dummy = 4;
    iframe->ebx = 5;
    iframe->edx = 6;
    iframe->ecx = 7;
    iframe->eax = 8;

    iframe->gs = 0;
    iframe->ds = USER_DATA_SELECTOR;
    iframe->es = USER_DATA_SELECTOR;
    iframe->fs = USER_DATA_SELECTOR;
    iframe->ss = USER_DATA_SELECTOR;
    iframe->cs = USER_CODE_SELECTOR;
    
    iframe->error = ONIX_MAGIC;
    // u32 stack3 = alloc_kpage(1);// todo replace to
    
    iframe->eip = (u32)target;
    iframe->eflags = (0<<12|0b10|1<<9);
    // iframe->esp = stack3 + PAGE_SIZE;
    iframe->esp = USER_STACK_TOP;

    asm volatile(
        "movl %0,%%esp\n"
        "jmp interrupt_exit\n" ::"m"(iframe)
    );
}



static void task_setup()
{
    //f000
    task_t * task = running_task();
    task->magic = ONIX_MAGIC;
    task->ticks = 1;//实现第一次调度

    memset(task_table,0,sizeof(task_table));
}

extern void idle_thread();
extern void init_thread();
extern void test_thread();

void task_init()
{
    list_init(&block_list);
    list_init(&sleep_list);
    task_setup();
 
    idle_task = task_create(idle_thread,"idle",1,KERNEL_USER);
    task_create(init_thread,"init",5,NORMAL_USER);
    task_create(test_thread,"test",5,KERNEL_USER);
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