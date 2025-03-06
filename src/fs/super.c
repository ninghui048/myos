#include <onix/fs.h>
#include <onix/buffer.h>
#include <onix/device.h>
#include <onix/assert.h>
#include <onix/string.h>
// #include <onix/stat.h>
// #include <onix/task.h>
// #include <onix/syscall.h>
// #include <onix/stdlib.h>
#include <onix/debug.h>

#define LOGK(fmt, args...) DEBUGK(fmt, ##args)

#define SUPER_NR 16

static super_block_t super_table[SUPER_NR]; // 超级块表
static super_block_t *root;                 // 根文件系统超级块

// 从超级块表中查找一个空闲块
super_block_t *get_free_super()
{
    for (size_t i = 0; i < SUPER_NR; i++)
    {
        super_block_t *sb = &super_table[i];
        if (sb->dev == EOF)
        {
            // assert(super->count == 0);
            return sb;
        }
    }
    panic("no more super block!!!");
}

// 获得设备 dev 的超级块
super_block_t *get_super(dev_t dev)
{
    for (size_t i = 0; i < SUPER_NR; i++)
    {
        super_block_t *sb = &super_table[i];
        // if (sb->type == FS_TYPE_NONE)
        //     continue;
        if (sb->dev == dev)
        {
            return sb;
        }
    }
    return NULL;
}
// 读设备 dev 的超级块
super_block_t *read_super(dev_t dev)
{
    super_block_t *super = get_super(dev);
    if (super)
    {
        // super->count++;
        return super;
    }

    LOGK("Reading super block of device %d\n", dev);

    // 获得空闲超级块
    super = get_free_super();
    // super->count++;
    //读取超级块
    buffer_t *buf = bread(dev,1);
    super->buf = buf;
    super->desc = (super_desc_t*)buf->data;
    super->dev = dev;
    assert(super->desc->magic == MINIX1_MAGIC);

    memset(super->imaps,0,sizeof(super->imaps));
    memset(super->zmaps,0,sizeof(super->zmaps));
    //读取inode位图
    //0 引导块，1超级块
    int idx = 2; //块位图从第2块开始

    for (int i = 0; i < super->desc->imap_blocks; i++)
    {
        assert(i<IMAP_NR);
        if ((super->imaps[i]=bread(dev,idx)))
            idx ++;
        else
            break;
    }
    //读取块位图
    for (int i = 0; i < super->desc->zmap_blocks; i++)
    {
        assert(i<ZMAP_NR);
        if ((super->zmaps[i]=bread(dev,idx)))
            idx ++;
        else
            break;
    }
    return super;
    

    // for (size_t i = 1; i < FS_TYPE_NUM; i++)
    // {
    //     fs_op_t *op = fs_get_op(i);
    //     if (!op)
    //         continue;
    //     if (op->super(dev, super) == EOK)
    //     {
    //         return super;
    //     }
    // }

    // put_super(super);
    // return NULL;
}
//挂载根文件系统
static void mount_root()
{
    LOGK("Mount root file system...\n");
    //这里假设主硬盘的第一个分区时跟文件系统
    device_t *device = device_find(DEV_IDE_PART,0);
    assert(device);

    //读取根文件系统超级快
    root = read_super(device->dev);
    root->iroot = iget(device->dev,1);//获得根目录inode
    root->imount = iget(device->dev,1);//根目录挂载inode
    
    idx_t idx = 0;
    inode_t * inode = iget(device->dev,1);

    //直接快
    idx = bmap(inode,3,true);
    //一级间接块
    idx = bmap(inode,7+7,true);
    //二级间接
    idx = bmap(inode,7+512*3+510,true);

    iput(inode);
}



void super_init()
{
    for(size_t i =0;i<SUPER_NR;++i)
    {
        super_block_t *sb = &super_table[i];
        sb->dev = EOF;
        sb->desc = NULL;
        sb->buf = NULL;
        sb->iroot = NULL;
        sb->imount = NULL;
        list_init(&sb->inode_list);
    }
    mount_root();
}


















// void put_super(super_t *super)
// {
//     if (!super)
//         return;
//     assert(super->count > 0);
//     super->count--;
//     if (super->count)
//         return;

//     super->type = FS_TYPE_NONE;
//     iput(super->imount);
//     iput(super->iroot);
//     brelse(super->buf);
// }



// // 挂载根文件系统
// static void mount_root()
// {
//     LOGK("Mount root file system...\n");
//     // 假设主硬盘第一个分区是根文件系统
//     device_t *device = device_find(DEV_IDE_PART, 0);
//     if (!device)
//     {
//         device = device_find(DEV_IDE_CD, 0);
//     }
//     if (!device)
//     {
//         panic("Cann't find available device.");
//     }

//     // 读根文件系统超级块
//     root = read_super(device->dev);
//     assert(root);

//     root->imount = root->iroot;
//     root->imount->count++;

//     root->iroot->mount = device->dev;
// }

// void super_init()
// {
    // for (size_t i = 0; i < SUPER_NR; i++)
    // {
    //     super_t *super = &super_table[i];
    //     super->dev = EOF;
    //     super->type = FS_TYPE_NONE;
    //     super->desc = NULL;
    //     super->buf = NULL;
    //     super->iroot = NULL;
    //     super->imount = NULL;
    //     super->block_size = 0;
    //     super->sector_size = 0;
    //     list_init(&super->inode_list);
    // }

    // mount_root();
// }
