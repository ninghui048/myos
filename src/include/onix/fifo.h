#ifndef ONIX_FIFO_H
#define ONIX_FIFO_H

#include<onix/types.h>

//处理的数据单位是字节
//和普通的循环队列还是有些区别
typedef struct fifo_t
{
    char *buf;  //存储数据的内存地址
    u32 length; //长度
    u32 head;   //头
    u32 tail;   //尾
} fifo_t;

void fifo_init(fifo_t *fifo, char *buf, u32 length);
bool fifo_full(fifo_t *fifo);
bool fifo_empty(fifo_t *fifo);
char fifo_get(fifo_t *fifo);
void fifo_put(fifo_t *fifo, char byte);

#endif