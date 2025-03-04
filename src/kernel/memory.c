#include<onix/memory.h>
#include<onix/types.h>
#include<onix/debug.h>
#include<onix/assert.h>
#include<onix/stdlib.h>
#include<onix/string.h>
#include<onix/bitmap.h>
#include<onix/multiboot2.h>

#define LOGK(fmt,args...) DEBUGK(fmt,##args)

#define ZONE_VALID 1    //ards可用内存区域
#define ZONE_RESERVED 1 //ards不可用区域
//12位 4K
#define IDX(addr) ((u32)addr>>12)          //获取addr的页索引
#define DIDX(addr) (((u32)addr>>22)& 0x3ff) //获取addr的页目录索引
#define TIDX(addr) (((u32)addr>>12)& 0x3ff) //获取addr的页表索引
#define PAGE(idx) ((u32)idx<<12)           //获取页索引 idx对应的也开始的位置
#define ASSERT_PAGE(addr) assert((addr & 0xfff)==0)
 

//内核虚拟内存存放地址
#define KERNEL_MAP_BITS 0x4000

//内核内存大小1M * 4 * 2 = 8M
#define KERNEL_MEMORY_SIZE (0x100000 * sizeof(KERNEL_PAGE_TABLE))
//定义
bitmap_t kernel_map;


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
    u32 count = 0;
    // ards_t * ptr;

    //如果是onix loader 进入内核
    if(magic == ONIX_MAGIC)
    {
        count = *(u32 *)addr;
        
        ards_t * ptr = (ards_t *)(addr + 4);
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
    }
    else if(magic == MULTIBOOT2_MAGIC)
    {
        u32 size = *(unsigned int *) addr;
        multi_tag_t *tag = (multi_tag_t*)(addr+8);
        LOGK("Announced mbi size 0x%x\n",size);
        while (tag->type!=MULTIBOOT_TAG_TYPE_END)
        {
            if(tag->type==MULTIBOOT_TAG_TYPE_MMAP)
                break;
            //下一个tag，对齐到了8个字节
            tag = (multi_tag_t * )((u32)tag+((tag->size +7 )&~7));
        }
        multi_tag_mmap_t * mtag = (multi_tag_mmap_t*)tag;
        multi_mmap_entry_t* entry = mtag->entries;
        while ((u32)entry<(u32)tag + tag->size)
        {
            LOGK("Memory base 0x%p size 0x%p type %d\n",
                (u32)entry->addr,(u32)entry->len,(u32)entry->type);
            count ++;
            if(entry->type == ZONE_VALID&&entry->len >memory_size)
            {
                memory_base = (u32)entry->addr;
                memory_size = (u32)entry->len;
            }
            entry = (multi_mmap_entry_t *)((u32)entry + mtag->entry_size);
        }
    }
    else{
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

    if (memory_size <KERNEL_MEMORY_SIZE)
    {
        panic("System memory is %dM too small,at least %dM needed\n",
            memory_size/MEMORY_BASE,KERNEL_MEMORY_SIZE/MEMORY_BASE
        );
    }
    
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

    //初始化内核虚拟内存位图，需要8位对齐，以页为单位
    u32 length = (IDX(KERNEL_MEMORY_SIZE)-IDX(MEMORY_BASE)) / 8;
    // 位图是一个字节8位
    // 1M的位置开始标记
    bitmap_init(&kernel_map,(u8*)KERNEL_MAP_BITS,length,IDX(MEMORY_BASE));
    bitmap_scan(&kernel_map,memory_map_pages);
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


//得到cr3寄存器
u32 get_cr3()
{
    //直接将moveax,cr3返回值在eax中
    asm volatile("movl %cr3,%eax\n");
}
//设置cr3寄存器，参数是页目录的地址
void set_cr3(u32 pde)
{
    ASSERT_PAGE(pde);
    asm volatile("movl %%eax,%%cr3\n"::"a"(pde));
}

//将cr0寄存器最高位 PE置为1，启用分页基址
static _inline void enable_page()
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

// //内核页目录
// #define KERNEL_PAGE_DIR 0X200000

// //内核页表
// #define KERNEL_PAGE_ENTRY 0x201000


//线性地址 = 逻辑地址 = 虚拟地址
void mapping_init()
{
    //pde 页目录表，初始化页目录表为空
    //页目录地址 0x1000
    page_entry_t *pde = (page_entry_t*)KERNEL_PAGE_DIR;
    memset(pde,0,PAGE_SIZE);

    idx_t index = 0;
    for(idx_t didx = 0;didx < (sizeof(KERNEL_PAGE_TABLE)/4);didx++)
    {   
        //2000 / 3000
        //pte=0x2000 --> pde[0]-> 00002  pde[1]-> 00003
        page_entry_t *pte = (page_entry_t *)KERNEL_PAGE_TABLE[didx];
        memset(pte,0,PAGE_SIZE);
        page_entry_t *dentry = &pde[didx];
        entry_init(dentry,IDX((u32)pte));
        for(size_t tidx=0;tidx<1024;tidx++,index++)
        {
            //第0页不映射，为造成空指针访问，缺页异常，便于排错
            if(index == 0)
                continue;
            //pte = 0x2000 --> pte[i] = i 
            page_entry_t * tentry = &pte[tidx];
            entry_init(tentry,index);
            memory_map[index]=1; //设置物理内存数组，该页被占用
        }

    }
    //最后一页指向自己
    //pde=1000 + 0x3ff * 4 = 0x1ffc  ped[1023]-> 00001 067
    page_entry_t *entry = &pde[1023];
    entry_init(entry,IDX(KERNEL_PAGE_DIR));
    
    //设置cr3寄存器 ， cr3寄存器保存页目录地址
    set_cr3((u32)pde);
    // BMB;
    //分页有效
    enable_page();
}
//获取页目录
static page_entry_t * get_pde()
{   
    //1111 1111 11_11 1111 1111  000
    return (page_entry_t *)(0xfffff000);
}
//获取页表
static page_entry_t*get_pte(u32 vaddr)
{
    //vaddr   0b0100_0000/0x00000  --> 0x010 &0x3ff --> 0x010--> 0000 0001 0000 0000 0000 0000
    //0x00010000 | 0xffc00000 --> 0xffc10000

    // ff 1100 0 0 0 0 0
    // DIDX(vaddr)获取了页目录索引 高10，左移12为   22位页内地址？
    //         0x0001 0000 0000 0000 0000
    //0xffc        0    0    0    0    0  
    //0xffc10000 
    return (page_entry_t*)(0xffc00000|(DIDX(vaddr)<<12));
}

static void flush_tlb(u32 vaddr)
{
    asm volatile(
        "invlpg (%0)"::"r"(vaddr)
        :"memory"
    );
}

//从位图中扫描count 个连续的页
static u32 scan_page(bitmap_t*map,u32 count)
{
    assert(count>0);
    int32 index = bitmap_scan(map,count);
    if(index==EOF)
    {
        panic("Scan page fail!!!");
    }
    //页地址
    u32 addr =PAGE(index);
    LOGK("Scan page 0x%p count %d\n",addr,count);
    return addr;
}
//与scan page相对应重置相应的页
static void reset_page(bitmap_t * map,u32 addr,u32 count)
{
    ASSERT_PAGE(addr);
    assert(count>0);
    u32 index =IDX(addr);

    for (size_t i = 0; i < count; i++)
    {
        assert(bitmap_test(map,index+i));
        bitmap_set(map,index+i,0);
    }

    
}

//分配count个连续的内核页
u32 alloc_kpage(u32 count)
{
    assert(count >0);
    u32 vaddr = scan_page(&kernel_map,count);
    LOGK("ALLOC kernel pages 0x%p count %d\n",vaddr,count);
    return vaddr;
}


//释放count个连续个内核页
void free_kpage(u32 vaddr,u32 count)
{
    ASSERT_PAGE(vaddr);
    assert(count>0);
    reset_page(&kernel_map,vaddr,count);
    LOGK("FREE kernel pages 0x%p count %d\n",vaddr,count);
}

// void memory_test()
// {
//     u32 *pages = (u32*)(0x200000);
//     u32 count =0x6fe;//0x700 - 2
//     for (size_t i = 0; i < count; i++)
//     {
//         pages[i] = alloc_kpage(1);
//         LOGK("0x%x\n",i);
//     }

//     for (size_t i = 0; i < count; i++)
//     {
//         free_kpage(pages[i],1);
//     }
// }


// void memory_test()
// {

//     // 通过映射将虚拟地址映射到任意物理地址
//     BMB;

//     //将20M 0x14 00000 -> 0001 0100 0 0 0 0 0
//     //内存映射到64M 0X40 00000 -> 0100 0 0 0 0 0 0 0

//     //还需要一个页表0x900000 -> 1001 0 0 0 0 0
//     //页目录0x010 页表0x000 页内偏移0x000
//     //虚拟地址0x4000 000  -->  0000   0100  00 00   0000   0000   / 000
//     //            
//     u32 vaddr = 0x4000000;//线性地址几乎可以是任意的
    
    
//     //0x01400000 = 0 0001 01 00 0000 0000  0 0 0
//     u32 paddr = 0x1400000;//物理地址必须要确定存在
//     u32 table = 0x900000; //页表必须是物理地址       页表基地址

//     //0xfffff000 --> 0xfffff ->    1111 1111 11_11 1111 1111


//     page_entry_t * pde = get_pde();//0xfffff000 页目录基址
//     //pde[0xfffff000 + 0x10] -->  00900
//     page_entry_t * dentry = &pde[DIDX(vaddr)];// DIDX(vaddr)获取高10位地址也就是页目录号
    
//     //将页目录号指向的地址设置为 获得高20位 页目录 + 页号，这里是线性地址
//     entry_init(dentry,IDX(table));//table >> 12  获得高20位 页目录 + 页号
//     //  900   1001 0000 0000  


//     //获取页表基址 
//     page_entry_t * pte = get_pte(vaddr);//0xffc10000 
//     //
//     //pte[0xffc10000  + 0] --> 1400
//     page_entry_t * tentry = &pte[TIDX(vaddr )];
//     entry_init(tentry,IDX(paddr));
//     /*
//     页目录表的页表项存储的是  页目录基址 + 页号 + 12位标记位
    
//     页目录表[X] = 页表的地址
    
//     页表实际存储的是 

//     页表[X] = 1400
    
//     */

    
//     BMB;
//     char *ptr = (char *)(0x4000000);
//     ptr[0] = 'a';

//     BMB;
    
//     entry_init(tentry,IDX(0X1500000));
//     flush_tlb(vaddr);

//     BMB;
//     ptr[2] = 'b';
//     BMB;
// }