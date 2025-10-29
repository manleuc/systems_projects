    lea $at, huh
    jalr $at, $ra

huh:
    add $t0, $zero, $zero
    addi $t0, $t0, 31
    halt
