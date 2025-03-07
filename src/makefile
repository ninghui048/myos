BUILD:=../build
SRC:=.

MULTIBOOT2:=0x10000
# ENTRYPOINT:=$(shell python -c "print(f'0x{$(MULTIBOOT2) + 64:x}')")
ENTRYPOINT:=0x10040


# 内核入口地址
# ENTRYPOINT:=0x10000

CFLAGS:= -m32 #32位程序
CFLAGS+= -fno-builtin # 不需要gcc内置函数
CFLAGS+= -fno-pic # 不需要位置无关的代码
CFLAGS+= -fno-pie # 不需要位置无关的可执行程序
CFLAGS+= -nostdlib # 不需要标准库
CFLAGS+= -fno-stack-protector # 不需要栈保护
CFLAGS:=$(strip ${CFLAGS})





DEBUG:= -g
INCLUDE:= -I$(SRC)/include

# 编译boot和loader
$(BUILD)/boot/%.bin: $(SRC)/boot/%.asm
	$(shell mkdir -p $(dir $@))
	nasm -f bin $< -o $@

# 编译kernel,.o文件是可重定位文件，需要链接成可执行程序
$(BUILD)/%.o: $(SRC)/%.asm
	$(shell mkdir -p $(dir $@))
	nasm -f elf32 $(DEBUG) $< -o $@


# 编译kernel,.o文件是可重定位文件，需要链接成可执行程序
$(BUILD)/%.o: $(SRC)/%.c
	$(shell mkdir -p $(dir $@))
	gcc $(CFLAGS) $(DEBUG) $(INCLUDE) -c $< -o $@


LDFLAGS:= -m elf_i386 \
	-static \
	-Ttext $(ENTRYPOINT) \
	--section-start=.multiboot2=$(MULTIBOOT2)
LDFLAGS:=$(strip ${LDFLAGS})





# 链接时需要start.o main.o
$(BUILD)/kernel.bin: \
	$(BUILD)/kernel/start.o \
	$(BUILD)/kernel/main.o  \
	$(BUILD)/kernel/io.o    \
	$(BUILD)/kernel/device.o    \
	$(BUILD)/kernel/console.o    \
	$(BUILD)/kernel/printk.o    \
	$(BUILD)/kernel/assert.o    \
	$(BUILD)/kernel/debug.o    \
	$(BUILD)/kernel/global.o    \
	$(BUILD)/kernel/thread.o    \
	$(BUILD)/kernel/task.o    \
	$(BUILD)/kernel/mutex.o    \
	$(BUILD)/kernel/schedule.o    \
	$(BUILD)/kernel/interrupt.o    \
	$(BUILD)/kernel/handler.o    \
	$(BUILD)/kernel/clock.o    \
	$(BUILD)/kernel/time.o    \
	$(BUILD)/kernel/rtc.o    \
	$(BUILD)/kernel/memory.o    \
	$(BUILD)/kernel/buffer.o    \
	$(BUILD)/kernel/gate.o    \
	$(BUILD)/kernel/keyboard.o    \
	$(BUILD)/kernel/arena.o    \
	$(BUILD)/kernel/ide.o    \
	$(BUILD)/kernel/system.o    \
	$(BUILD)/fs/super.o    \
	$(BUILD)/fs/bmap.o    \
	$(BUILD)/fs/inode.o    \
	$(BUILD)/fs/namei.o    \
	$(BUILD)/fs/file.o    \
	$(BUILD)/lib/vsprintf.o    \
	$(BUILD)/lib/fifo.o    \
	$(BUILD)/lib/bitmap.o    \
	$(BUILD)/lib/stdlib.o    \
	$(BUILD)/lib/string.o   \
	$(BUILD)/lib/printf.o   \
	$(BUILD)/lib/list.o   \
	$(BUILD)/buildin/osh.o   \
	$(BUILD)/lib/syscall.o  

	$(shell mkdir -p $(dir $@))
	ld ${LDFLAGS} $^ -o $@

# ld -m elf_i386 -static $^ -o $@ -Ttext $(ENTRYPOINT)



# loader加载内核更方便
# 将.bss段写在文件中，
# 避免在加载过程中动态解析
$(BUILD)/system.bin:$(BUILD)/kernel.bin
	objcopy -O binary $< $@

# 生成kernel符号
$(BUILD)/system.map:$(BUILD)/kernel.bin
	nm $< | sort > $@

include utils/image.mk
include utils/cdrom.mk
include utils/cmd.mk





# 清理文件
.PHONY:clean
clean:
	rm -rf bx_enh_dbg.ini
	rm -rf $(BUILD)
	rm -rf *.img

