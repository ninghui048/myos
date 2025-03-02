#ifndef ONIX_RTC_H
#define ONIX_RTC_H
#include<onix/types.h>

void set_alarm(u32 secs);
//偏移地址 addr
u8 cmos_read(u8 addr);
void cmos_write(u8 addr,u8 value);

#endif