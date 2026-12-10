# void thread_switch(struct context *old, struct context *new)
#
# a0 = old, a1 = new
#
# Saves the registers the C calling convention says must survive a call
# (ra, sp and s0-s11) into *old, then loads the same registers from
# *new. The "ret" at the end jumps to new's ra, so we come out running
# whatever thread new belongs to, on its own stack.
#
# Each register takes 8 bytes. The order matches struct context in
# uthread.c: ra, sp, s0, s1, ..., s11.

        .text
        .globl thread_switch
thread_switch:
        # save the old thread
        sd ra,   0(a0)
        sd sp,   8(a0)
        sd s0,  16(a0)
        sd s1,  24(a0)
        sd s2,  32(a0)
        sd s3,  40(a0)
        sd s4,  48(a0)
        sd s5,  56(a0)
        sd s6,  64(a0)
        sd s7,  72(a0)
        sd s8,  80(a0)
        sd s9,  88(a0)
        sd s10, 96(a0)
        sd s11, 104(a0)

        # load the new thread
        ld ra,   0(a1)
        ld sp,   8(a1)
        ld s0,  16(a1)
        ld s1,  24(a1)
        ld s2,  32(a1)
        ld s3,  40(a1)
        ld s4,  48(a1)
        ld s5,  56(a1)
        ld s6,  64(a1)
        ld s7,  72(a1)
        ld s8,  80(a1)
        ld s9,  88(a1)
        ld s10, 96(a1)
        ld s11, 104(a1)

        ret
