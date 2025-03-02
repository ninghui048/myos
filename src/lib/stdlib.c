#include<onix/stdlib.h>

void delay(u32 count)
{
    while (count--)
    {
        ;
    }
}
void hang()
{
    while (true)
    {
        ;
    }
}

//bcd转整数
u8 bcd_to_bin(u8 value)
{
    return (value & 0xf) + (value>>4) * 10;
}
//整数转bcd
u8 bin_to_bcd(u8 value)
{
    return (value/10) * 0x10 + (value%10);
}