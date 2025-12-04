# By Anima, see http://www.atari-forum.com/viewtopic.php?t=26825
# Modified by GliGli for SGDK compatibility

.global lz4_decode

.text
lz4_decode:
    move.l    4(sp),a0
    move.l    8(sp),a1
    move.l    12(sp),d0
    movem.l   a2-a6/d2-d6,-(sp)
    move.l    a0,d5
    move.l    a1,d6
    move.w    a1,a5
    suba.w    d0,a5

    addq.l    #7,a0
    lea       little_endian+4,a2
    moveq     #0,d2
    move.w    #0xf,d4

next_block:
    move.b    (a0)+,-(a2)
    move.b    (a0)+,-(a2)
    move.b    (a0)+,-(a2)
    move.b    (a0)+,-(a2)
    move.l    (a2)+,d3

    bmi       copy_uncompressed_block
    beq       end_of_compressed_data

    lea       (a0,d3.w),a4
    bra.s     next_token

    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+

short_match_copy_start:

    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+

next_token:
    moveq     #0,d0
    move.b    (a0)+,d0

    move.w    d0,d3
    lsr.w     #4,d3
    beq.s     match_data_only

    cmp.w     d4,d3
    beq.s     additional_literal_length

    add.w     d3,d3
    neg.w     d3
    moveq     #0,d1
    jmp       literal_copy_start(pc,d3.w)

additional_literal_length:
    move.b    (a0)+,d2
    add.w     d2,d3
    not.b     d2
    beq.s     additional_literal_length

    move.w    d3,d1
    lsr.w     #4,d1
    and.w     d4,d3
    add.w     d3,d3
    neg.w     d3
    jmp       literal_copy_start(pc,d3.w)

next_block_trampoline:
    bra.s     next_block

long_literal_copy_loop:
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
literal_copy_start:
    dbra      d1,long_literal_copy_loop

process_match_data:
    cmpa.l    a4,a0
    beq.s     next_block_trampoline

match_data_only:
    moveq     #0,d3
    move.b    (a0)+,-(a2)
    move.b    (a0)+,-(a2)
    move.w    (a2)+,d3
    move.l    a1,a3
    suba.l    d3,a3

    cmpa.l    d6,a3
    bge.s     in_current_frame
    suba.w    a5,a3
in_current_frame:

    and.w     d4,d0
    cmp.w     d4,d0
    beq.s     additional_match_length

    add.w     d0,d0
    neg.w     d0
    move.w    d0,a6
    jmp       short_match_copy_start(a6)
    
additional_match_length:
    move.b    (a0)+,d2
    add.w     d2,d0
    not.b     d2
    beq.s     additional_match_length

    move.w    d0,d3
    lsr.w     #4,d0
    and.w     d4,d3
    add.w     d3,d3
    neg.w     d3
    jmp       match_copy_start(pc,d3.w)

long_match_copy_loop:
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
    move.b    (a3)+,(a1)+
match_copy_start:
    dbra      d0,long_match_copy_loop

    bra.w     short_match_copy_start

copy_uncompressed_block:
    move.w    d3,d0
    lsr.w     #4,d3
    and.w     d4,d0
    add.w     d0,d0
    neg.w     d0
    jmp       block_copy_start(pc,d0.w)

block_copy_loop:
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+
    move.b    (a0)+,(a1)+

block_copy_start:
    dbra      d3, block_copy_loop

    bra       next_block
 
end_of_compressed_data:
    move.l    a0,d1
    sub.l     d5,d1
    move.l    a1,d0
    sub.l     d6,d0
    swap.w    d0
    move.w    d1,d0

    movem.l   (sp)+,a2-a6/d2-d6

    rts

.data
little_endian:
   ds.l   1