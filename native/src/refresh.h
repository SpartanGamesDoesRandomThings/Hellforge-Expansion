#ifndef HFE_REFRESH_H
#define HFE_REFRESH_H
#include <math.h>
typedef struct Sample { float previous; int valid; } Sample;
/* A private copy with an independent modifier keeps it. Resolve the copy anew every poll. */
static inline int refresh_speed(Sample *s, float effective, float *current)
{
    int changed = 0;
    if (!isfinite(effective) || effective < 0.0f) { s->valid = 0; return 0; }
    if (s->valid && effective != s->previous && *current == s->previous) {
        *current = effective;
        changed = 1;
    }
    s->previous = effective;
    s->valid = 1;
    return changed;
}
#endif
