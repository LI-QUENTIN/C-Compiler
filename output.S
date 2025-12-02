    addi sp, sp, -8
    sw ra, 0(sp)
    sw fp, 4(sp)
    addi fp, sp, 8
.globl main
main:
    call read
    mv t0, a0
    mv t0, t0
    call read
    mv t1, a0
    mv t1, t1
    mv t3, t0
    mv t4, t1
    add t2, t3, t4
    mv a0, t2
    call write
    li t5, 0
    mv a0, t5
    j main.ret
main.ret:
    mv a0, a0
    ret
    lw ra, 0(sp)
    lw fp, 4(sp)
    addi sp, sp, 8
    ret
