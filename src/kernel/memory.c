#include<onix/memory.h>
#include<onix/types.h>
#include<onix/debug.h>
#include<onix/assert.h>
#include<onix/stdlib.h>
#include<onix/string.h>
#include<onix/bitmap.h>
#include<onix/multiboot2.h>
#include<onix/task.h>
#define LOGK(fmt,args...) DEBUGK(fmt,##args)

#define ZONE_VALID 1    //ards可用内存区域
#define ZONE_RESERVED 1 //ards不可用区域
//12位 4K
#define IDX(addr) ((u32)addr>>12)          //获取addr的页索引
#define DIDX(addr) (((u32)addr>>22)& 0x3ff) //获取addr的页目录索引
#define TIDX(addr) (((u32)addr>>12)& 0x3ff) //获取addr的页表索引
#define PAGE(idx) ((u32)idx<<12)           //获取页索引 idx对应的也开始的位置
#define ASSERT_PAGE(addr) assert((addr & 0xfff)==0)
 
#define PDE_MASK 0xFFC00000

//内核虚拟内存存放地址
#define KERNEL_MAP_BITS 0x6000

//内核内存大小1M * 4 * 2 = 8M
// #define KERNEL_MEMORY_SIZE (0x100000 * sizeof(KERNEL_PAGE_TABLE))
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

static u32 get_page()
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
//得到cr2寄存器
u32 get_cr2()
{
    //直接将moveax,cr2返回值在eax中
    asm volatile("movl %cr2,%eax\n");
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
//获取页表,获取虚拟地址 vaddr对应的页表
static page_entry_t*get_pte(u32 vaddr,bool create)
{
    //找到页目录
    page_entry_t *pde = get_pde();
    //找到页目录索引
    u32 idx = DIDX(vaddr);
    //找到页表
    page_entry_t *entry = &pde[idx];
    //已创建，或没有创建但在内存
    assert(create || (!create&&entry->present));
    //通过最后一项  真实地址0xffc00000  从找回去可以修改页目录表了
    //idx<<12 22位有效
    page_entry_t *table = (page_entry_t*)(PDE_MASK|(idx<<12));
    //不存在则创建一个页表
    if (!entry->present)
    {
        LOGK("Get and create page table entry for 0x%p\n",vaddr);
        u32 page = get_page();//获取一页物理内存
        //初始化写入页表
        entry_init(entry,IDX(page));
        memset(table,0,PAGE_SIZE);
    }
    return table;
    //vaddr   0b0100_0000/0x00000  --> 0x010 &0x3ff --> 0x010--> 0000 0001 0000 0000 0000 0000
    //0x00010000 | 0xffc00000 --> 0xffc10000

    // ff 1100 0 0 0 0 0
    // DIDX(vaddr)获取了页目录索引 高10，左移12为   22位页内地址？
    //         0x0001 0000 0000 0000 0000
    //0xffc        0    0    0    0    0  
    //0xffc10000 
    // return (page_entry_t*)(0xffc00000|(DIDX(vaddr)<<12));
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
// 将 vaddr 映射物理内存
void link_page(u32 vaddr)
{
    ASSERT_PAGE(vaddr);

    //得到页表
    page_entry_t *pte = get_pte(vaddr,true);
    //拿到页表pte[TIDX(vaddr)]的地址
    //页框的入口地址
    page_entry_t *entry = &pte[TIDX(vaddr)];

    //当前进程
    task_t *task = running_task();
    //当前进程对应的位图
    bitmap_t *map = task->vmap;
    //这也对应的索引
    u32 index = IDX(vaddr);

    // 如果页面已存在，则直接返回
    //已经被映射好了
    if (entry->present)
    {
        //位图index位置为1
        assert(bitmap_test(map,index));
        return;
    }
    ////位图index位置为0
    assert(!bitmap_test(map,index));
    //置为1
    bitmap_set(map,index,true);
    //找到一页物理内存
    u32 paddr = get_page();
    //初始化为入口
    entry_init(entry,IDX(paddr));
    //刷新快表
    flush_tlb(vaddr);

    LOGK("LINK from 0x%p to 0x%p\n", vaddr, paddr);
}

// 去掉 vaddr 对应的物理内存映射
void unlink_page(u32 vaddr)
{
    ASSERT_PAGE(vaddr);

    //得到页表
    page_entry_t *pte = get_pte(vaddr,true);
    //拿到页表pte[TIDX(vaddr)]的地址
    //页框的入口地址
    page_entry_t *entry = &pte[TIDX(vaddr)];

    //当前进程
    task_t *task = running_task();
    //当前进程对应的位图
    bitmap_t *map = task->vmap;
    //这也对应的索引
    u32 index = IDX(vaddr);
    
    if (!entry->present)
    {
        assert(!bitmap_test(map,index));
        return;
    }
    assert(entry->present&&bitmap_test(map,index));

    entry->present = false;

    bitmap_set(map,index,false);
    //物理地址
    u32 paddr = PAGE(entry->index);

    DEBUGK("UNLINK from 0x%p to 0x%p\n", vaddr, paddr);

    put_page(paddr);

    flush_tlb(vaddr);
}
// 拷贝一页返回拷贝后的物理地址
static u32 copy_page(void *page)
{
    u32 paddr = get_page();
    u32 vaddr = 0;

    page_entry_t *entry = get_pte(vaddr, false);
    entry_init(entry, IDX(paddr));
    // flush_tlb(vaddr);

    memcpy((void *)vaddr, (void *)page, PAGE_SIZE);

    entry->present = false;
    // flush_tlb(vaddr);

    return paddr;
}
// 拷贝当前页目录
page_entry_t *copy_pde()
{
    task_t *task = running_task();

    page_entry_t * pde = (page_entry_t *)alloc_kpage(1);
    memcpy(pde, (void *)task->pde, PAGE_SIZE);

    // 将最后一个页表指向页目录自己，方便修改
    page_entry_t *entry = &pde[1023];
    entry_init(entry, IDX(pde));

    page_entry_t *dentry = NULL;

    for (size_t didx = (sizeof(KERNEL_PAGE_TABLE)/4); didx < 1023; didx++)
    {
        dentry = &pde[didx];
        if (!dentry->present)
            continue;

        page_entry_t *pte = (page_entry_t *)(PDE_MASK | (didx << 12));

        for (size_t tidx = 0; tidx < 1024; tidx++)
        {
            entry = &pte[tidx];
            if (!entry->present)
                continue;

            // 对应物理内存引用大于 0
            assert(memory_map[entry->index] > 0);
            //置为只读
            entry->write = false;
            
            // 对应物理页引用加 1
            memory_map[entry->index]++;

            assert(memory_map[entry->index] < 255);
        }
        u32 paddr = copy_page(pte);
        dentry->index = IDX(paddr);
    }
    set_cr3(task->pde);
    return pde;
}

//释放当前页目录
void free_pde()
{
    task_t *task = running_task();
    assert(task->uid!=KERNEL_USER);

    page_entry_t * pde = get_pde();

    for (size_t didx = 2; didx < 1023; ++didx)
    {
        page_entry_t * dentry = &pde[didx];
        if(!dentry->present)
        {
            continue;
        }
        page_entry_t *pte = (page_entry_t*)(PDE_MASK | (didx<<12 ));
        for (size_t tidx = 0; tidx < 1024; ++tidx)
        {
            page_entry_t *entry = &pte[tidx];
            if(!entry->present)
                continue;
            assert(memory_map[entry->index]>0);
            //释放页表项对应的内存区域
            put_page(PAGE(entry->index));
        }
        //释放页表
        put_page(PAGE(dentry->index));
    }
    //释放页目录
    free_kpage(task->pde,1);
    LOGK("free pages %d\n",free_pages);
}




int32 sys_brk(void *addr)
{
    LOGK("task brk 0x%p\n", addr);
    u32 brk = (u32)addr;
    ASSERT_PAGE(brk);

    task_t *task = running_task();
    assert(task->uid != KERNEL_USER);

    assert(KERNEL_MEMORY_SIZE<=brk&&brk<USER_STACK_BOTTOM);

    u32 old_brk = task->brk;
    // 原来的 > 现在的，释放
    if (old_brk > brk)
    {
        for (u32 page = brk; page < old_brk; page += PAGE_SIZE)
        {
            unlink_page(page);
        }
    }//太大了
    else if (IDX(brk - old_brk) > free_pages)
    {
        // out of memory
        return -1;
    }

    task->brk = brk;
    return 0;
}




typedef struct page_error_code_t
{
    u8 present : 1;
    u8 write : 1;
    u8 user : 1;
    u8 reserved0 : 1;
    u8 fetch : 1;
    u8 protection : 1;
    u8 shadow : 1;
    u16 reserved1 : 8;
    u8 sgx : 1;
    u16 reserved2;
} _packed page_error_code_t;

void page_fault(
    u32 vector,
    u32 edi, u32 esi, u32 ebp, u32 esp,
    u32 ebx, u32 edx, u32 ecx, u32 eax,
    u32 gs, u32 fs, u32 es, u32 ds,
    u32 vector0, u32 error, u32 eip, u32 cs, u32 eflags)
{
    assert(vector == 0xe);
    u32 vaddr = get_cr2();
    LOGK("fault address 0x%p eip 0x%p\n", vaddr, eip);

    page_error_code_t *code = (page_error_code_t *)&error;
    task_t *task = running_task();

    assert(KERNEL_MEMORY_SIZE <= vaddr&&vaddr<USER_STACK_TOP);


    if(code->present)
    {
        assert(code->write);

        page_entry_t *pte = get_pte(vaddr,false);
        page_entry_t *entry = &pte[TIDX(vaddr)];
        assert(entry->present);
        assert(memory_map[entry->index]>0);
        if(memory_map[entry->index]==1)
        {
            entry->write = true;
            LOGK("WRITE page for 0x%p\n",vaddr);
        }
        else{
            void *page = (void *)PAGE(IDX(vaddr));
            u32 paddr = copy_page(page);
            memory_map[entry->index] --;
            entry_init(entry,IDX(paddr));
            flush_tlb(vaddr);
            LOGK("COPY page for 0x%p\n",vaddr);
        }
        return;
    }

    if (!code->present && (vaddr<task->brk ||vaddr>= USER_STACK_BOTTOM))
    {
        u32 page = PAGE(IDX(vaddr));
        link_page(page);
        // BMB;
        return;
    }

    panic("page fault!!!");
}

    