#ifndef KMEANS_H
#define KMEANS_H

#include "types.h"

float_t get_distance(RGB *x, RGB *y);
Kmeans kmeans(RGB *pixels, int img_size);

#endif