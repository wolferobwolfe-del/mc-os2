/* Checked integer arithmetic for a compiler without __typeof__ and overflow builtins.
   Part of the OS/2 port of GNU Midnight Commander. */
#ifndef MCOS2_STDCKDINT_H
#define MCOS2_STDCKDINT_H

/* The operands are calculated with 64 bits, signed or unsigned like the result */
#define MCOS2_CKD(op, r, a, b) \
    mcos2_ckd (op, (long long) (a), (long long) (b), (r), (int) sizeof (*(r)), \
               (*(r)) * 0 - 1 < 0)
#define ckd_add(r, a, b) MCOS2_CKD ('+', r, a, b)
#define ckd_sub(r, a, b) MCOS2_CKD ('-', r, a, b)
#define ckd_mul(r, a, b) MCOS2_CKD ('*', r, a, b)

int mcos2_ckd (int op, long long a, long long b, void *r, int size, int is_signed);

#endif
