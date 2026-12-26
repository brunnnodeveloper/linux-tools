#include <asm/unistd.h>
.text
.globl kernel_pid
.type kernel_pid, @function
kernel_pid:
    /* ABI Linux x86-64: número em RAX, resultado em RAX. */
    mov $__NR_getpid, %eax
    syscall
    ret
.size kernel_pid, .-kernel_pid
.section .note.GNU-stack,"",@progbits
