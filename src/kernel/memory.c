#include<onix/memory.h>
#include<onix/types.h>
#include<onix/debug.h>
#include<onix/assert.h>
#include<onix/stdlib.h>
#include<onix/string.h>

#define LOGK(fmt,args...) DEBUGK(fmt,##args)

#define ZONE_VALID 1    //ards可用内存区域
#define ZONE_RESERVED 1 //ards不可用区域
//12位 4K
#define IDX(addr) ((u32)addr>>12) //获取addr的页索引
#define PAGE(idx) ((u32)idx<<12)  //获取页索引 idx对应的也开始的位置
#define ASSERT_PAGE(addr) assert((addr & 0xfff)==0)
 


typedef struct ards_t
{
    u64 base;//内存基地址
    u64 size;//内存长度
    u32 type;//类型
}_packed ards_t;


static u32 memory_base = 0;//可用内存基地址，应该等于1M
static u32 memory_size = 0;//可用内存大小
static u32 total_pages = 0;//所有内存页数
static u32 free_pages = 0; //空闲内存页数

#define used_pages (total_pages-free_pages) //已用页数

void memory_init(u32 magic,u32 addr)
{
    u32 count;
    ards_t * ptr;

    //如果是onix loader 进入内核
    if(magic == ONIX_MAGIC)
    {
        count = *(u32 *)addr;
        ptr = (ards_t *)(addr + 4);
        for (size_t i = 0; i < count; i++,ptr++)
        {
            LOGK("Memory base 0x%p size 0x%p type %d\n",
                (u32)ptr->base,(u32)ptr->size,(u32)ptr->type);
            if(ptr->type==ZONE_VALID&&ptr->size>memory_size)
            {
                memory_base = (u32)ptr->base;
                memory_size = (u32)ptr->size;
            }
        }
    }else{
        panic("Memory init magic unknow 0x%p\n",magic);
    }
    LOGK("ARDS count %d\n",count);
    LOGK("Memory base 0x%p\n",(u32)memory_base);
    LOGK("Memory size 0x%p\n",(u32)memory_size);

    assert(memory_base == MEMORY_BASE);//内存开始位置为1M
    assert((memory_size&0xfff) == 0);    //要求按页对齐

    total_pages = IDX(memory_size) + IDX(MEMORY_BASE);
    free_pages = IDX(memory_size);

    LOGK("Total pages %d\n",total_pages);
    LOGK("Free pages %d\n",free_pages);
}





static u32 start_page = 0;  //可分配的物理内存起始位置
static u8 *memory_map;      //物理内存数组
static u32 memory_map_pages;//物理内存数组占用的页数

void memory_map_init()
{
    //初始化物理内存数组
    memory_map = (u8 *)memory_base;
    //激素那物理内存数组占用的页数
    memory_map_pages = div_round_up(total_pages,PAGE_SIZE);
    LOGK("Memory map page count %d\n",memory_map_pages);

    free_pages -= memory_map_pages;

    //清空物理内存数组
    memset((void*)memory_map,0,memory_map_pages * PAGE_SIZE);

    //前1M的内存位置以及物理内存数组已经占用的页， 已被占用
    start_page = IDX(MEMORY_BASE) + memory_map_pages;
    for (size_t i = 0; i < start_page; ++i)
    {
        memory_map[i] = 1;
    }

    LOGK("Total pages %d free pages %d\n",total_pages,free_pages);
}

static u32 get_pages()
{
    for(size_t i = start_page;i<total_pages;++i)
    {
        //如果物理内存没有占用
        if(!memory_map[i])
        {
            memory_map[i]=1;
            free_pages--;
            assert(free_pages >= 0);
            u32 page = ((u32)i) << 12;
            LOGK("GET page 0x%p\n",page);
            return page;
        }
    }
    panic("Out of Memory!!!");
}
static void put_page(u32 addr)
{
    ASSERT_PAGE(addr);
    u32 idx = IDX(addr);

    //idx > 开始位置  并且 idx < 总页面数
    assert(idx>=start_page && idx<total_pages);

    //保证至少有一个引用
    assert((memory_map[idx])>=1);

    //物理引用减一
    memory_map[idx]--;
    //若为0，则空闲页+1
    if(!memory_map[idx])
    {
        free_pages ++;
    }
    assert(free_pages>0 &&free_pages<total_pages);
    LOGK("PUT page 0x%p\n",addr);
}

// void memory_test()
// {
//     u32 pages[10];
//     for (size_t i = 0; i < 10; ++i)
//     {
//         pages[i] = get_pages();
//     }
//     for (size_t i = 0; i < 10; ++i)
//     {
//         put_page(pages[i]);
//     }
// }
//得到cr3寄存器
u32 inline get_cr3()
{
    //直接将moveax,cr3返回值在eax中
    asm volatile("movl %cr3,%eax\n");
}
//设置cr3寄存器，参数是页目录的地址
void inline set_cr3(u32 pde)
{
    ASSERT_PAGE(pde);
    asm volatile("movl %%eax,%%cr3\n"::"a"(pde));
}

//将cr0寄存器最高位 PE置为1，启用分页基址
static inline void enable_page()
{
    //0x80000000
    asm volatile(
        "movl %cr0,%eax\n"
        "orl $0x80000000,%eax\n"
        "movl %eax,%cr0\n"
    );
}

//初始化页表项
//页表指针，页内偏移
static void entry_init(page_entry_t*entry,u32 index)
{
    *(u32*)entry = 0;
    entry->present = 1;
    entry->write = 1;
    entry->user = 1;
    entry->index = index;
    // 1110  0000 0000 201位
    // 0000 0000 0010 0000 0001    0000 0000 0111
    //高20位表示页内地址 = 基址 + 页号  低12位表示 当前页表项信息
}

//内核页目录
#define KERNEL_PAGE_DIR 0X200000

//内核页表
#define KERNEL_PAGE_ENTRY 0x201000


//线性地址 = 逻辑地址 = 虚拟地址
void mapping_init()
{
    //pde 页目录表，初始化页目录表为空
    //页目录地址
    page_entry_t *pde = (page_entry_t*)KERNEL_PAGE_DIR;
    memset(pde,0,PAGE_SIZE);

    //将页目录表的第0页设置为 页表KERNEL_PAGE_ENTRY
    //一个页表项占用4B，页目录的0号位保存页表的地址
    entry_init(&pde[0],IDX(KERNEL_PAGE_ENTRY));//00201007 0000
    //1110000
    //初始页表为空
    page_entry_t *pte = (page_entry_t*)KERNEL_PAGE_ENTRY;
    memset(pte,0,PAGE_SIZE);

    //初始化1024个页
    page_entry_t *entry;
    for (size_t tidx = 0; tidx < 1024; ++tidx)
    {
        entry = &pte[tidx];//页表起始地址
        entry_init(entry,tidx);
        memory_map[tidx]=1; //设置物理内存数组，该页被占用
    }
    BMB;
    //设置cr3寄存器 ， cr3寄存器保存页目录地址
    set_cr3((u32)pde);
    BMB;
    //分页有效
    enable_page();
    
}