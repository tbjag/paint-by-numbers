#ifndef KMEANS_H
#define KMEANS_H

#include "types.h"

float_t get_distance(rgb *x, rgb *y);
Kmeans kmeans(rgb *pixels, int img_size);

#endif