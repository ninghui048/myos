boot.bin: boot.asm
	nasm -f bin boot.asm -o boot.bin
master.img:boot.bin
ifeq ("$(wildcard master.img)","")
	yes|bximage -q -mode=create -hd=16 -sectsize=512 -imgmode=flat master.img
endif
	dd if=boot.bin of=master.img bs=512 count=1 conv=notrunc

.PHONY:




.PHONY:clean
clean:
	rm -rf bx_enh_dbg.ini
	rm -rf *.bin
	rm -rf *.img
.PHONY:bochs
bochs:master.img
	bochs -q
