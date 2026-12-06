#ifndef ONIX_SYSCALL_H
#define ONIX_SYSCALL_H

#include<onix/types.h>

#if 0
#include<asm/unistd_32.h>
#endif
typedef enum syscall_t
{
    SYS_NR_TEST,
    SYS_NR_EXIT=1,
    SYS_NR_FORK=2,
    SYS_NR_READ=3,
    SYS_NR_WRITE=4,
    SYS_NR_OPEN=5,
    SYS_NR_CLOSE=6,
    SYS_NR_WAITPID=7,
    SYS_NR_CREAT=8,
    SYS_NR_LIINK=9,
    SYS_NR_UNLINK=10,
    SYS_NR_CHDIR=12,
    SYS_NR_TIME=13,
    SYS_NR_LSEEK=19,
    SYS_NR_GETPID=20,
    SYS_NR_MKDIR=39,
    SYS_NR_RMDIR=40,
    SYS_NR_BRK=45,
    SYS_NR_UMASK=60,
    SYS_NR_CHROOT=61,
    SYS_NR_GETPPID=64,
    SYS_NR_READDIR=89,
    SYS_NR_YIELD=158,
    SYS_NR_SLEEP=162,
    SYS_NR_GETCWD=183,
    SYS_NR_CLEAR=200,
}syscall_t;

//系统调用

u32 test();

pid_t fork();
void exit(int status);
pid_t waitpid(pid_t pid,int32 *status);


void yield();
void sleep(u32 ms);

pid_t getpid(); // 获取进程 ID
pid_t getppid(); // 获取父进程 ID
pid_t fork(); // 复制进程

int32 brk(void *addr);


//打开
fd_t open(char * filename,int flags,int mode);
//创建普通文件
fd_t creat(char *filename,int mode);
//关闭
void close(fd_t fd);

int read(fd_t fd,char * buf,int len);
int write(fd_t fd,char*buf,int len);
int lseek(fd_t fd,off_t offset,int whence);


// 获取当前路径
char *getcwd(char *buf, size_t size);
// 切换当前目录
int chdir(char *pathname);
// 切换根目录
int chroot(char *pathname);

// 读取目录
int readdir(fd_t fd, void *dir, int count);



int mkdir(char*pathname,int mode);
int rmdir(char*pathname);

int link(char *oldname,char *newname);
int unlink(char *filename);

// 清屏
void clear();

time_t time();

mode_t umask(mode_t mask);
#endif