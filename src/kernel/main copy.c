#include<onix/onix.h>
int magic = ONIX_MAGIC; 
char message[] = "hello onix!!!";//.data
char buf[1024];
void kernel_init()
{
    //文本显示器内存位置
    char * video = (char *) 0xb8000;
    //shift + F11跳出函数调用调试
    for (int i = 0; i < sizeof(message); i++)
    {
        video[i * 2] = message[i];
    }
    
}
