/* rax is the scanner's decided ends in a block. r12 tracks space in units of
 * four bytes so the existing K3 capacity and return tests work unchanged. */
.macro EMIT
        test    rax, rax
        jz      89f
        popcnt  rcx, rax
        mov     rdx, rbx
        sub     rdx, r12
        shr     rdx, 2
        cmp     rcx, rdx
        jbe     88f
        mov     r10, -1
        bzhi    r10, r10, rdx
        pdep    rax, r10, rax              /* keep only the first remaining ends */
        mov     rcx, rdx
88:     lea     r12, [r12 + rcx*4]
        mov     rdx, qword ptr [rsp + S_A]
        mov     r10, qword ptr [rdx + K3_SIZE]
        mov     qword ptr [r10], rax
        mov     dword ptr [r10 + 8], r13d
        add     r10, 16
        mov     qword ptr [rdx + K3_SIZE], r10
        cmp     r12, rbx
        jae     L(exit)
89:
.endm

.macro EMIT_FINAL
        mov     rdx, qword ptr [rsp + S_A]
        mov     r10, qword ptr [rdx + K3_SIZE]
        mov     qword ptr [r10], 1
        mov     dword ptr [r10 + 8], r14d
        add     r10, 16
        mov     qword ptr [rdx + K3_SIZE], r10
.endm

.macro LAST_END
        mov     r10, qword ptr [rcx + K3_SIZE]
        bsr     rdx, qword ptr [r10 - 16]
        add     edx, dword ptr [r10 - 8]
.endm
