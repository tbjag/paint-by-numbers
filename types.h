#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <math.h>

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} RGB;

typedef struct {
    int r;
    int g;
    int b;
} RGB_Sum;

typedef struct {
    RGB key;
    int value;
} Color_Count;

typedef struct {
    RGB         *centroids;
    Color_Count *lookup;
} Kmeans;

#define BITS_CHOP 2
#define K 10
#define DELTA_DIFF 1

#endif