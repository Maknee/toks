/* Store only the selected table, immediately before the aligned original
 * key table. Both tables have sizes that are multiples of its alignment. */
#ifdef TOKS_KEY_MASK
        .irp width,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        .if \width <= 8
        .quad 0
        .else
        .quad (1 << (8 * (\width - 8))) - 1
        .endif
        .endr
#endif
