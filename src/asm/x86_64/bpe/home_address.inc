.macro HOME_ADDRESS mask:vararg
        rorx    eax, edi, 26
        and     rax, \mask
        add     rax, rbp
.endm
