movl $10, -4(%rbp)
cmpl %ecx, %eax
jge .L1
movl -4(%rbp), %esi
movl $1, %esi
!imull
!setl
!jmp
!movl $99
!movl $0, %esi
