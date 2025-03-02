#ifndef ONIX_TIME_H
#define ONIX_TIME_H

#include<onix/types.h>

#define CMOS_ADDR 0x70 // CMOS 地址寄存器
#define CMOS_DATA 0x71 // CMOS 数据寄存器



typedef struct tm
{
    int tm_sec; //秒[0,59]
    int tm_min; //分[0,59]
    int tm_hour;//小时[0,23]
    int tm_mday;//1个月天数[0,31]
    int tm_mon; //月份[0,11]
    int tm_year;//从1900开始的年数
    int tm_wday;//1星期中的某天[0,6]
    int tm_yday;//一年中的某天[0,365]
    int tm_isdst;//夏令时标志
}tm;


void time_read_bcd(tm *time);
void time_read(tm *time);

time_t mktime(tm *time);



#endif