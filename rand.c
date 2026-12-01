#include "rand.h"
#include <stdlib.h>

// Uniform random integer in [0, bound - 1] without modulo bias
int rand_uniform(int bound) {
    int limit = RAND_MAX - (RAND_MAX % bound);
    int r;
    do {
        r = rand();
    } while (r >= limit);
    return r % bound;
}

// Samples k unique integers from [min, max] (inclusive) into out_samples
void sample_knuth(int min, int max, int k, int *out_samples) {
    int n = max - min + 1;
    int selected = 0;

    for (int i = 0; i < n && selected < k; i++) {
        int remaining = n - i;
        int needed = k - selected;
        
        // Pick current element with probability (needed / remaining)
        if (rand_uniform(remaining) < needed) {
            out_samples[selected++] = min + i;
        }
    }
}