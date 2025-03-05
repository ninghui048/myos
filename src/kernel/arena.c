#include <onix/arena.h>
#include <onix/memory.h>
#include <onix/string.h>
#include <onix/stdlib.h>
#include <onix/assert.h>

// #define BUF_COUNT 4 // 堆内存缓存页数量

extern u32 free_pages;
// arena 描述符表，7个描述符
static arena_descriptor_t descriptors[DESC_COUNT];

// arena 初始化
void arena_init()
{
    //一块大小16B
    u32 block_size = 16;
    //16 32 64 128 256 512 1024
    for (size_t i = 0; i < DESC_COUNT; i++)
    {
        arena_descriptor_t *desc = &descriptors[i];
        desc->block_size = block_size;
        //也开头存放一个arena结构体
        desc->total_block = (PAGE_SIZE - sizeof(arena_t)) / block_size;
        desc->page_count = 0;
        list_init(&desc->free_list);
        block_size <<= 1; // block *= 2;
    }
}

// 获得 arena 第 idx 块内存指针
static void *get_arena_block(arena_t *arena, u32 idx)
{
    //idx合法
    assert(arena->desc->total_block > idx);
    //起始位置是arena，arena+16B是所有块开始的位置
    void *addr = (void *)(arena + 1);
    //第idx块地址 这里连续分配
    u32 gap = idx * arena->desc->block_size;
    return addr + gap;
}
//找到block这块内存对应的arena
static arena_t *get_block_arena(block_t *block)
{
    return (arena_t *)((u32)block & 0xfffff000);
}

//申请
void *kmalloc(size_t size)
{
    arena_descriptor_t *desc = NULL;
    arena_t *arena;
    block_t *block;
    char *addr;
    //大于1024，找不到对应的块，分配内存页
    if (size > 1024)
    {
        //内存开始存放arena，总共需要的大小
        u32 asize = size + sizeof(arena_t);
        //需要几页内存，得到页数
        u32 count = div_round_up(asize, PAGE_SIZE);
        //申请count个页
        arena = (arena_t *)alloc_kpage(count);
        //页初始化为零
        memset(arena, 0, count * PAGE_SIZE);
        //arena初始化
        arena->large = true;
        arena->count = count;
        arena->desc = NULL;
        arena->magic = ONIX_MAGIC;
        //内存块开始的地址指针
        addr = (char *)((u32)arena + sizeof(arena_t));
        //返回
        return addr;
    }

    //size <1024
    //
    //从描述符中找到第一个大于等于size的描述符
    for (size_t i = 0; i < DESC_COUNT; i++)
    {
        desc = &descriptors[i];
        if (desc->block_size >= size)
            break;
    }
    //描述符不为空
    assert(desc != NULL);

    //如果描述符空闲列表为空，没有空闲块
    if (list_empty(&desc->free_list))
    {
        //申请一页内存
        arena = (arena_t *)alloc_kpage(1);
        //清空
        memset(arena, 0, PAGE_SIZE);
        //count ++
        desc->page_count++;

        //初始化新申请页的arena
        arena->desc = desc;
        arena->large = false;
        arena->count = desc->total_block;
        arena->magic = ONIX_MAGIC;

        //遍历每一块，每一块大小为 16/32/64/128/256/512/1024
        for (size_t i = 0; i < desc->total_block; i++)
        {
            //第i块指针
            block = get_arena_block(arena, i);
            //没有在空闲队列中
            assert(!list_search(&arena->desc->free_list, block));
            //加入空闲队列
            list_push(&arena->desc->free_list, block);
            //已加入空闲队列
            assert(list_search(&arena->desc->free_list, block));
        }
    }
    //空闲列表不为空，则拿出一块内存的指针分配
    //从后往前
    block = list_pop(&desc->free_list);
    //找到这块的arena
    arena = get_block_arena(block);
    //是否合法
    assert(arena->magic == ONIX_MAGIC && !arena->large);

    // memset(block, 0, desc->block_size);
    //count --
    arena->count--;
    // 返回分配内存的指针
    return block;
}
//释放
// 假设kalloc和kfree一定成对出现，不调用，就找不到block了
void kfree(void *ptr)
{
    //不为空
    assert(ptr);
    //转化为块
    block_t *block = (block_t *)ptr;
    //获得当前块的arena
    arena_t *arena = get_block_arena(block);
    //是否合法
    assert(arena->large == 1 || arena->large == 0);
    assert(arena->magic == ONIX_MAGIC);
    //超过1024B
    if (arena->large)
    {
        //当前页全部释放
        free_kpage((u32)arena, arena->count);
        return;
    }
    // 没有超过，空闲block加入空闲队列
    list_push(&arena->desc->free_list, block);
    //count ++
    arena->count++;
    //如果所有块都被释放
    if (arena->count == arena->desc->total_block)
    {
        //遍历每一块，移除队列
        for (size_t i = 0; i < arena->desc->total_block; i++)
        {
            //找到起始arena
            block = get_arena_block(arena, i);
            //确定存在
            assert(list_search(&arena->desc->free_list, block));
            //移除空闲队列
            list_remove(block);
            //确定已移除
            assert(!list_search(&arena->desc->free_list, block));
        }
        //页数--
        arena->desc->page_count--;
        // assert(arena->desc->page_count >= BUF_COUNT);
        //释放一整页
        free_kpage((u32)arena, 1);
    }
}
