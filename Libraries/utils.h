#ifndef UTILS_H_
#define UTILS_H_

#include <stdint.h>

#define bit(n) (1UL << (n))
#define bit_istrue(w,mask) (((w) & (mask)) != 0)
#define bit_isfalse(w,mask) (((w) & (mask)) == 0)
#define bit_true(w,mask) ((w) |= mask)
#define bit_false(w,mask) ((w) &= ~(mask))

#define max(x,y) ((x)>(y) ? (x):(y))
#define min(x,y) ((x)<(y) ? (x):(y))

#define SOME_LARGE_VALUE 1.0E38
#define UINT_MAX         4294967295

typedef struct {
	uint32_t call_count;
	float average_call_cycles;
	uint32_t max_call_cycles;
} statistics_t;

void update_statistics(statistics_t *st, uint32_t new_time);

#endif /* UTILS_H_ */
