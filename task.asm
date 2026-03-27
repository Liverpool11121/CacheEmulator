.equ STEP, 1024
.equ BASE, 0x10000

li t1, 1

li t2, BASE + 0*STEP
sb t1, 0(t2)
lbu t3, 0(t2)

li t2, BASE + 1*STEP
sb t1, 0(t2)
lbu t3, 0(t2)

li t2, BASE + 2*STEP
sb t1, 0(t2)
lbu t3, 0(t2)

li t2, BASE + 3*STEP
sb t1, 0(t2)
lbu t3, 0(t2)

li t2, BASE + 4*STEP
sb t1, 0(t2)
lbu t3, 0(t2)

li t2, BASE + 0*STEP
lbu t4, 0(t2)

li t2, BASE + 5*STEP
lbu t5, 0(t2)

li t2, BASE + 6*STEP
lbu t5, 0(t2)

li t2, BASE + 7*STEP
lbu t5, 0(t2)

li t2, BASE + 8*STEP
lbu t5, 0(t2)

li t2, BASE + 9*STEP
lbu t5, 0(t2)

addi t0, t0, 0x100
addi t0, t0, 0x100
addi t0, t0, 0x100

ebreak
