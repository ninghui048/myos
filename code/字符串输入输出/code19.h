#ifndef ONIX_STDAGE_H
#define ONIX_STDAGE_H

typedef char *va_list;

#define va_start(ap,v)(ap=(va_list)&v + sizeof(char*))
//((ap = ap + 1) - 1 )
//1、先将ap向后移动，只有一个赋值操作
//2、用移动后的地址 - sizeof(char*) 获得当前地址
//3、取出当前的地址
#define va_arg(ap,t)(*(t *)((ap += sizeof(char*)) - sizeof(char*)))
#define va_end(ap)(ap = (va_list)0)


#endif