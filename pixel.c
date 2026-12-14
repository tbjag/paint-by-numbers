#include <math.h>
#include "types.h"
#include "kmeans.h"
#include <stdlib.h>
#include <stdio.h>
#include "stb_ds.h"

void preprocess(rgb *pixels, int img_size) {
    for (int i = 0; i < img_size; i++) {
        pixels[i].r = pixels[i].r >> BITS_CHOP << BITS_CHOP;
        pixels[i].g = pixels[i].g >> BITS_CHOP << BITS_CHOP;
        pixels[i].b = pixels[i].b >> BITS_CHOP << BITS_CHOP;
    } 
}

void build_distance_matrix(float_t *matrix, rgb *color_palette) {
    // will take in a single array and we run manipulation to create 2D
    float_t distance;
    rgb c1, c2;
    for (int j = 0; j < K; j++) {
        for (int i = 0; i < K; i++) {
            c1 = color_palette[j];
            c2 = color_palette[i];
            distance = get_distance(&c1, &c2);
            matrix[i * K + j] = distance;
            matrix[j * K + i] = distance;
        }
    }
}

void strip_pixel(int *color_idx, int height, int width, float_t *matrix) {
    int count = 0;
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            int cur = color_idx[y * width + x];
            int top = color_idx[(y - 1) * width + x];
            int bottom = color_idx[(y + 1) * width + x];
            int left = color_idx[y * width + x -1];
            int right = color_idx[y * width + x + 1];

            if (cur != top && cur != bottom && cur != left && cur != right) {
                // do nothing
            } else if (cur != top && cur != bottom) {
                if (matrix[cur * K + top] < matrix[cur * K + bottom]) {
                    color_idx[y * width + x] = top;
                } else {
                    color_idx[y * width + x] = bottom;
                }
                count++;
            } else if (cur != left && cur != right) {
                if (matrix[cur * K + left] < matrix[cur * K + right]) {
                    color_idx[y * width + x] = left;
                } else {
                    color_idx[y * width + x] = right;
                }
                count++;
            }
        }
    }
    printf("Stripped %d pixels\n", count);;
}

void pixel_cleanup(Kmeans *k_means, int height, int width, rgb *pixels,int *color_idx){
    // create distance matrix
    float_t *distance_matrix = calloc(K * K, sizeof(float_t));
    build_distance_matrix(distance_matrix, k_means->centroids);

    // we look in the lookup the indices compared to the original img
    int img_size = height * width;
    for (int i = 0; i < img_size; i++) {
        color_idx[i] = hmget(k_means->lookup, pixels[i]);
    }
    
    int pixel_strip_runs = 20;
    for (int i = 0; i < pixel_strip_runs; i++) {
        strip_pixel(color_idx, height, width, distance_matrix);
    }
    //@todo delete distance matrix here
}