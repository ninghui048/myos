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
	$(BUILD)/kernel/gate.o    \
	$(BUILD)/kernel/keyboard.o    \
	$(BUILD)/kernel/arena.o    \
	$(BUILD)/kernel/ide.o    \
	$(BUILD)/lib/vsprintf.o    \
	$(BUILD)/lib/fifo.o    \
	$(BUILD)/lib/bitmap.o    \
	$(BUILD)/lib/stdlib.o    \
	$(BUILD)/lib/string.o   \
	$(BUILD)/lib/printf.o   \
	$(BUILD)/lib/list.o   \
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


# 写入硬盘
$(BUILD)/master.img:$(BUILD)/boot/boot.bin \
	$(BUILD)/boot/loader.bin \
	$(BUILD)/system.bin \
	$(BUILD)/system.map 

	yes|bximage -q -mode=create -hd=16 -sectsize=512 -imgmode=flat $@
# 将boot.bin 写入主引导扇区
	dd if=$(BUILD)/boot/boot.bin of=$@ bs=512 count=1 conv=notrunc
# 将loader.bin 写入硬盘
	dd if=$(BUILD)/boot/loader.bin of=$@ bs=512 count=4 seek=2 conv=notrunc
# 测试 system.bin 小于100k,否则修改下面的count
	test -n "$$(find $(BUILD)/system.bin -size -100k)"
# 将system.bin 写入硬盘
	dd if=$(BUILD)/system.bin of=$@ bs=512 count=200 seek=10 conv=notrunc


$(BUILD)/kernel.iso:$(BUILD)/kernel.bin $(SRC)/utils/grub.cfg
# 检测文件是否合法
	grub-file --is-x86-multiboot2 $<
# 创建iso目录
	mkdir -p $(BUILD)/iso/boot/grub
# 拷贝内核文件
	cp $< $(BUILD)/iso/boot
# 拷贝grub配置文件
	cp $(SRC)/utils/grub.cfg $(BUILD)/iso/boot/grub
# 生成 iso文件
	grub-mkrescue -o $@ $(BUILD)/iso

image: $(BUILD)/master.img


.PHONY:test
test:$(BUILD)/master.img


# 清理文件
.PHONY:clean
clean:
	rm -rf bx_enh_dbg.ini
	rm -rf $(BUILD)
	rm -rf *.img

# 启动bochs
.PHONY:bochs
bochs:$(BUILD)/master.img
	bochs -q -f ../bochs/bochsrc -unlock

.PHONY:bochsg
bochsg:$(BUILD)/master.img
	bochs-gdb -q -f ../bochs/bochsrc.grub -unlock

.PHONY:bochsb
bochsb:$(BUILD)/kernel.iso
	bochs -q -f ../bochs/bochsrc.grub -unlock


QEMU:= qemu-system-i386 \
	-m 32M \
	-audiodev pa,id=hda \
	-machine pcspk-audiodev=hda\
	-rtc base=localtime

QEMU_DISK:=-boot c\
	-drive file=$(BUILD)/master.img,if=ide,index=0,media=disk,format=raw \

QEMU_CDROM:=-boot d\
	-drive file=$(BUILD)/kernel.iso,media=cdrom\

QEMU_DEBUG:= -s -S

.PHONY:qemu
qemu:$(BUILD)/master.img
	$(QEMU) $(QEMU_DISK) 

.PHONY:qemug
qemug:$(BUILD)/master.img
	$(QEMU) $(QEMU_DISK) $(QEMU_DEBUG)

.PHONY:qemub
qemub:$(BUILD)/kernel.iso
	$(QEMU) $(QEMU_CDROM) \
	$(QEMU_DEBUG)


# 转化为虚拟机可以运行的
$(BUILD)/master.vmdk:$(BUILD)/master.img
	qemu-img convert -O vmdk $< $@

.PHONY:vmdk
vmdk:$(BUILD)/master.vmdk