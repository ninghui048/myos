#include <onix/fifo.h>
#include <onix/assert.h>

//移动指针的方法(pos + 1) % fifo->length
static _inline u32 fifo_next(fifo_t *fifo, u32 pos)
{
    return (pos + 1) % fifo->length;
}
//队列初始化
void fifo_init(fifo_t *fifo, char *buf, u32 length)
{
    fifo->buf = buf;
    fifo->length = length;
    fifo->head = 0;
    fifo->tail = 0;
}
//判断队列满 头指针的下一个指针是尾指针 队列满
bool fifo_full(fifo_t *fifo)
{
    bool full = (fifo_next(fifo, fifo->head) == fifo->tail);
    return full;
}
//队列空  头指针==尾指针
bool fifo_empty(fifo_t *fifo)
{
    return (fifo->head == fifo->tail);
}
//从队列中获得一个字节
char fifo_get(fifo_t *fifo)
{
    assert(!fifo_empty(fifo));
    char byte = fifo->buf[fifo->tail];
    fifo->tail = fifo_next(fifo, fifo->tail);
    return byte;
}
//压入队列一个字节
//队列已满，将最开始压入的丢弃
void fifo_put(fifo_t *fifo, char byte)
{
    while (fifo_full(fifo))
    {
        fifo_get(fifo);
    }
    fifo->buf[fifo->head] = byte;
    fifo->head = fifo_next(fifo, fifo->head);
}
