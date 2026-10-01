#ifndef UTILS_H_
#define UTILS_H_

#define bit(n) (1UL << (n))
#define bit_istrue(w,mask) (((w) & (mask)) != 0)
#define bit_isfalse(w,mask) (((w) & (mask)) == 0)
#define bit_true(w,mask) ((w) |= mask)
#define bit_false(w,mask) ((w) &= ~(mask))

#define max(x,y) ((x)>(y) ? (x):(y))
#define min(x,y) ((x)<(y) ? (x):(y))

#define SOME_LARGE_VALUE 1.0E38

#endif /* UTILS_H_ */
