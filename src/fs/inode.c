#include <onix/fs.h>
#include <onix/syscall.h>
#include <onix/assert.h>
#include <onix/debug.h>
#include <onix/buffer.h>
#include <onix/arena.h>
#include <onix/string.h>
#include <onix/stdlib.h>



#define LOGK(fmt, args...) DEBUGK(fmt, ##args)

#define INODE_NR 64

static inode_t inode_table[INODE_NR];

// 申请一个 inode
inode_t *get_free_inode()
{
    for (size_t i = 0; i < INODE_NR; i++)
    {
        inode_t *inode = &inode_table[i];
        if (inode->dev == EOF)
        {
            return inode;
        }
    }
    panic("no more inode!!!");
}

// 释放一个 inode
void put_free_inode(inode_t *inode)
{
    assert(inode != inode_table);
    assert(inode->count == 0);
    inode->dev = EOF;
    // assert(!inode->buf);
    // assert(!inode->desc);
    // assert(!inode->super);
    // assert(!inode->op);
    // assert(!inode->rxwaiter);
    // assert(!inode->txwaiter);
}

// 获取根 inode
inode_t *get_root_inode()
{
    return inode_table;
}
// 计算 inode nr 对应的块号
static inline idx_t inode_block(super_block_t *super, idx_t nr)
{
    // inode 编号 从 1 开始
    return 2 + super->desc->imap_blocks + super->desc->zmap_blocks + (nr - 1) / BLOCK_INODES;
}
// 从已有 inode 中查找编号为 nr 的 inode
inode_t *find_inode(dev_t dev, idx_t nr)
{
    super_block_t *super = get_super(dev);
    assert(super);
    list_t *list = &super->inode_list;

    for (list_node_t *node = list->head.next; node != &list->tail; node = node->next)
    {
        inode_t *inode = element_entry(inode_t, node, node);
        if (inode->nr == nr)
        {
            return inode;
        }
    }
    return NULL;
}
// 获得设备 dev 的 nr inode
inode_t *iget(dev_t dev, idx_t nr)
{
    inode_t *inode = find_inode(dev, nr);
    if (inode)
    {
        inode->count++;
        inode->atime = time();

        return inode;
    }

    super_block_t *super = get_super(dev);
    assert(super);

    assert(nr <= super->desc->inodes);

    inode = get_free_inode();
    inode->dev = dev;
    inode->nr = nr;
    inode->count = 1;

    // 加入超级块 inode 链表
    list_push(&super->inode_list, &inode->node);

    idx_t block = inode_block(super, inode->nr);
    buffer_t *buf = bread(inode->dev, block);

    inode->buf = buf;

    // 将缓冲视为一个 inode 描述符数组，获取对应的指针；
    inode->desc = &((inode_desc_t *)buf->data)[(inode->nr - 1) % BLOCK_INODES];

    inode->ctime = inode->desc->mtime;
    inode->atime = time();

    return inode;
}

// 释放 inode
void iput(inode_t *inode)
{
    if (!inode)
        return;

    //TODO: need write
    if(inode->buf->dirty)
    {
        bwrite(inode->buf);
    }

    inode->count --;
    if(inode->count)
    {
        return;
    }
    //释放inode 对应的缓冲
    brelse(inode->buf);
    //从超级块链表中移除
    list_remove(&inode->node);

    //释放inode内存
    put_free_inode(inode);
}

void inode_init()
{
    
    for (size_t i = 0; i < INODE_NR; i++)
    {
        inode_t *inode = &inode_table[i];
        inode->dev = EOF;
    }
}
