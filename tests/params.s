	.file	"params.c"
	.text
	.globl	add
	.type	add, @function
add:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$4, %esp 
	# 此时栈里情况
	# 栈顶  刚刚push 的ebp           0
	# call add 压入的下一命令地址    -4
	# a = 5                        -8   
	# b = 3                        -12

	movl	8(%ebp), %edx
	movl	12(%ebp), %eax
	addl	%edx, %eax
	movl	%eax, -4(%ebp)
	movl	-4(%ebp), %eax
	leave
	ret
	.size	add, .-add
	.globl	main
	.type	main, @function
main:
	pushl	%ebp
	movl	%esp, %ebp
	subl	$12, %esp
	movl	$5, -12(%ebp)
	movl	$3, -8(%ebp)
	pushl	-8(%ebp)
	pushl	-12(%ebp)
	call	add
	addl	$8, %esp;压入两个参数恢复到之前状态

	movl	%eax, -4(%ebp)


	movl	$0, %eax
	leave
	ret
	.size	main, .-main
	.section	.note.GNU-stack,"",@progbits
