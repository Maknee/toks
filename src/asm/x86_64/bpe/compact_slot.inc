/* A 16-byte slot holds seven bytes and their length in the first qword.
 * The second qword holds the ordinary first two ID lanes, including count.
 * The caller clears this worker's active slots before using a new epoch. */
#ifdef TOKS_COMPACT_ANSWER
#if defined(TOKS_COMPACT_WAYS) || TOKS_COMPACT_ANSWER < 1 || TOKS_COMPACT_ANSWER > 4
#error "Select a direct compact answer format from 1 through 4"
#endif
#include "compact_answer.inc"
#endif
.macro COMPACT_ADDRESS
        and     edi, dword ptr [r11 + 136]
        lea     rdi, [r11 + rdi + 192]
.endm

.macro COMPACT_LOOKUP
        /* The normal bounds check already proved that sixteen bytes are readable.
         * rax and rdx also form the canonical 16-byte key if this lookup misses. */
        lea     edi, [rcx*8]
        bzhi    rax, qword ptr [rsi], rdi
        mov     rdx, rcx
        shl     rdx, 56
        mov     r10, rax
        or      r10, rdx
        xor     edi, edi
        crc32   rdi, r10
        COMPACT_ADDRESS
#ifdef TOKS_COMPACT_ANSWER
        COMPACT_ANSWER_READ
#else
        cmp     qword ptr [rdi], r10
        jne     L(compact_miss)
        vmovq   xmm2, qword ptr [rdi + 8]
        vmovd   ecx, xmm2
        vpand   xmm2, xmm5, xmm2
        vmovq   qword ptr [r12], xmm2
        shr     ecx, 29
        lea     r12, [r12 + rcx*4]
#endif
        jmp     L(next)
L(compact_miss):
        /* Ordinary slots are 32-aligned. Mark this compact fill destination
         * until the model or BPE supplies the answer. Never read a marked address. */
        lea     rsi, [rdi + 1]
        vmovq   xmm0, rax
        vpinsrq xmm0, xmm0, rdx, 1
        mov     edi, HSEED
        crc32   rdi, rax
        crc32   rdi, rdx
        mov     rax, rsi
        jmp     L(cmiss)
.endm

.macro COMPACT_FILL addr,low,key,value,count,done
        test    \low, 1
        jz      82f
        cmp     \count, 2
        ja      \done
        vmovq   rcx, \key
        vpextrq r10, \key, 1
        or      r10, rcx
#if TOKS_COMPACT_ANSWER >= 2
        COMPACT_ANSWER_STORE \addr,\value,\count
#else
        mov     qword ptr [\addr - 1], r10
        vmovq   qword ptr [\addr + 7], \value
#endif
        jmp     \done
82:
.endm
