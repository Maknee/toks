/* r13d is the current piece end. A zero record after the last group ends K5. */
L(next):
        mov     ebx, r13d
L(mask_advance):
        test    r8, r8
        jnz     L(mask_bit)
        mov     rdx, qword ptr [rsp + S_ENDE]
        mov     r8, qword ptr [rdx]
        test    r8, r8
        jz      L(done)
        mov     r9d, dword ptr [rdx + 8]
        add     rdx, 16
        mov     qword ptr [rsp + S_ENDE], rdx
L(mask_bit):
        tzcnt   r13, r8
        blsr    r8, r8
        add     r13d, r9d
        jmp     L(loop)
