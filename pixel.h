#include <math.h>
#include "types.h"

#ifndef PIXEL_H
#define PIXEL_H

void preprocess(rgb *pixels, int img_size);

void build_distance_matrix(float_t *matrix, rgb *color_palette);

void pixel_cleanup(Kmeans *k_means, int height, int width, rgb *pixels,int *color_idx);

#endif