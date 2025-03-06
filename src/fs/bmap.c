#include<onix/fs.h>
#include<onix/bitmap.h>
#include<onix/debug.h>
#include<onix/assert.h>
#include<onix/string.h>
#include<onix/buffer.h>

#define LOGK(fmt,args...) DEBUGK(fmt,##args)

// 分配一个文件块
idx_t balloc(dev_t dev)
{
    super_block_t *super = get_super(dev);
    assert(super);
    
    buffer_t *buf =NULL;
    idx_t bit = EOF;
    bitmap_t map;
    for(size_t i =0;i<ZMAP_NR;++i)
    {
        buf = super->zmaps[i];
        assert(buf);

        //将整个缓冲区作为位图
        bitmap_make(&map,buf->data,BLOCK_SIZE,i * BLOCK_BITS + super->desc->firstdatazone-1);
        //从位图中扫描一位
        bit = bitmap_scan(&map,1);
        if(bit!=EOF)
        {
            //如果扫描成功，则标记缓冲区脏，终止查找
            assert(bit<super->desc->zones);
            buf->dirty = true;
            break;
        }
    }
    bwrite(buf);
    return bit;
}

//释放一个文件块
void bfree(dev_t dev,idx_t idx)
{
    super_block_t *super = get_super(dev);
    assert(super!=NULL);
    assert(idx< super->desc->zones);

    buffer_t *buf;
    bitmap_t map;
    for (size_t i = 0; i < ZMAP_NR; i++)
    {
        //跳过开始的块
        if(idx > BLOCK_BITS *(i+1))
        {
            continue;
        }
        buf = super->zmaps[i];
        assert(buf);

        //将整个缓冲区作为位图
        bitmap_make(&map,buf->data,BLOCK_SIZE,i * BLOCK_BITS + super->desc->firstdatazone-1);
        
        //将idx对应位置的位图置为0
        assert(bitmap_test(&map,idx));
        bitmap_set(&map,idx,0);

        //标记缓冲区脏
        buf->dirty = true;
        break;
    }
    bwrite(buf);
}

// 分配一个文件系统 inode
idx_t ialloc(dev_t dev)
{
    super_block_t *super = get_super(dev);
    assert(super!=NULL);
    
    buffer_t *buf =NULL;
    idx_t bit = EOF;
    bitmap_t map;

    for(size_t i =0;i<IMAP_NR;++i)
    {
        buf = super->imaps[i];
        assert(buf!=NULL);

        //将整个缓冲区作为位图
        bitmap_make(&map,buf->data,BLOCK_BITS,i * BLOCK_BITS );
        //从位图中扫描一位
        bit = bitmap_scan(&map,1);
        if(bit!=EOF)
        {
            //如果扫描成功，则标记缓冲区脏，终止查找
            assert(bit < super->desc->inodes);
            buf->dirty = true;
            break;
        }
    }
    bwrite(buf);
    return bit;
}

//释放一个文件系统 inode
void ifree(dev_t dev,idx_t idx)
{
    super_block_t *super = get_super(dev);
    assert(super!=NULL);
    assert(idx < super->desc->inodes);
    
    buffer_t *buf =NULL;
    bitmap_t map;
    for(size_t i =0;i<IMAP_NR;++i)
    {
        //跳过开始的块
        if(idx > BLOCK_BITS *(i+1))
        {
            continue;
        }
        buf = super->imaps[i];
        assert(buf);

        bitmap_make(&map,buf->data,BLOCK_BITS,i * BLOCK_BITS);
        
        //将idx对应位置的位图置为0
        assert(bitmap_test(&map,idx));
        bitmap_set(&map,idx,0);

        //标记缓冲区脏
        buf->dirty = true;
        break;
    }
    bwrite(buf);
}