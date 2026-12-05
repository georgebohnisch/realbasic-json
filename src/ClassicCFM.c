/* Indirect CFM calls use a transition vector containing code and TOC addresses.
 * Adapted from REALBasic TLS's MIT-licensed CFM bridge by George Böhnisch.
 */
#if !defined(__MWERKS__) || !defined(__POWERPC__)
#error Classic Metrowerks PowerPC only
#endif

typedef unsigned long long ClassicUInt64;

void __ptr_glue(void);
void __shr2u(void);
void __shl2i(void);
void __save_fpr_28(void);
void __restore_fpr_28(void);
ClassicUInt64 __div2u(ClassicUInt64 dividend, ClassicUInt64 divisor);
ClassicUInt64 __mod2u(ClassicUInt64 dividend, ClassicUInt64 divisor);
double __cvt_ull_dbl(ClassicUInt64 value);
double __cvt_sll_dbl(long long value);

asm void __ptr_glue(void)
{
    smclass GL
    stw     r2,20(r1)
    lwz     r11,0(r12)
    lwz     r2,4(r12)
    mtctr   r11
    bctr
}

/* Logical right shift of r3:r4 by r5 (0..63), returning r3:r4. */
asm void __shr2u(void)
{
    smclass PR
    subfic  r6,r5,32
    addi    r8,r5,-32
    slw     r7,r3,r6
    srw     r8,r3,r8
    srw     r4,r4,r5
    srw     r3,r3,r5
    or      r4,r4,r7
    or      r4,r4,r8
    blr
}

/* Left shift of r3:r4 by r5 (0..63), returning r3:r4. */
asm void __shl2i(void)
{
    smclass PR
    subfic  r6,r5,32
    addi    r8,r5,-32
    srw     r7,r4,r6
    slw     r8,r4,r8
    slw     r3,r3,r5
    slw     r4,r4,r5
    or      r3,r3,r7
    or      r3,r3,r8
    blr
}

/* The yyjson reader's CW 8.3 prologue and epilogue call these with r1
 * at the caller's stack frame. Its general register saves end at -36(r1).
 * Leave r0 (the caller's saved LR) and the return value untouched.
 */
asm void __save_fpr_28(void)
{
    smclass PR
    stfd    f28,-32(r1)
    stfd    f29,-24(r1)
    stfd    f30,-16(r1)
    stfd    f31,-8(r1)
    blr
}

asm void __restore_fpr_28(void)
{
    smclass PR
    lfd     f28,-32(r1)
    lfd     f29,-24(r1)
    lfd     f30,-16(r1)
    lfd     f31,-8(r1)
    blr
}

/* Binary long division with unsigned shifts, comparisons and subtraction.
 * The carry accounts for a partial remainder that briefly needs 65 bits.
 */
static ClassicUInt64 divide_unsigned(ClassicUInt64 dividend, ClassicUInt64 divisor,
                                    ClassicUInt64 *remainder)
{
    ClassicUInt64 quotient = 0;
    ClassicUInt64 partial = 0;
    unsigned bit;
    for (bit = 0; bit < 64; ++bit) {
        ClassicUInt64 carry = partial >> 63;
        partial = (partial << 1) | (dividend >> 63);
        dividend <<= 1;
        quotient <<= 1;
        if (carry || partial >= divisor) {
            partial -= divisor;
            quotient |= 1;
        }
    }
    *remainder = partial;
    return quotient;
}

ClassicUInt64 __div2u(ClassicUInt64 dividend, ClassicUInt64 divisor)
{
    ClassicUInt64 remainder;
    return divide_unsigned(dividend, divisor, &remainder);
}

ClassicUInt64 __mod2u(ClassicUInt64 dividend, ClassicUInt64 divisor)
{
    ClassicUInt64 remainder;
    divide_unsigned(dividend, divisor, &remainder);
    return remainder;
}

/* Each half and the multiplication by 2^32 are exact in binary64. */
double __cvt_ull_dbl(ClassicUInt64 value)
{
    return (double)(unsigned long)(value >> 32) * 4294967296.0
        + (double)(unsigned long)value;
}

double __cvt_sll_dbl(long long value)
{
    return (double)(long)((ClassicUInt64)value >> 32) * 4294967296.0
        + (double)(unsigned long)value;
}
