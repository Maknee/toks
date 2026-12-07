/* For a 32-bit CRC h and a line mask m, the slot offset is
 * ((h & m) << 6) | ((h >> 26) & 32). A six-bit left rotation
 * puts both bit fields in their final positions. API cache sizes
 * use fewer than 26 bits for the line index. Form the byte mask
 * once per batch. The full CRC in edi is still needed on a miss. */
.macro HOME_ADDRESS mask:vararg
        rorx    eax, edi, 26
        and     rax, \mask
        add     rax, rbp
.endm
