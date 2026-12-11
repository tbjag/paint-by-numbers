#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "stb_ds.h"
#include "kmeans.h"
#include "rand.h"
#include "types.h"

float_t get_distance(RGB *x, RGB *y) {
    int r = (int)x->r - (int)y->r;
    int g = (int)x->g - (int)y->g;
    int b = (int)x->b - (int)y->b;
    float res = (float_t)(r*r + g*g + b*b);
    return sqrtf(res);
}

// what is this _t
float_t step_kmeans(int count, Color_Count *color_counts, RGB *centroids, int *assignments){
    // assignment
    float_t min_distance = 0;
    int min_dist_centroid_idx = 0;
    float_t distance = 0;
    for (int i = 0; i < count; i++) {
        min_dist_centroid_idx = 0;
        min_distance = FLT_MAX;
        for (int centroid_idx = 0; centroid_idx < K; centroid_idx++) {
            distance = get_distance(&color_counts[i].key, &centroids[centroid_idx]);
            if (distance < min_distance) {
                min_dist_centroid_idx = centroid_idx;
                min_distance = distance;
            }
        }
        assignments[i] = min_dist_centroid_idx;
    }

    RGB_Sum centroid_sums[K]= {0};
    int centroid_counts[K] = {0};
    for (int i = 0; i < count; i++) {
        RGB pixel = color_counts[i].key;
        int pixel_count = color_counts[i].value;
        int centroid_idx = assignments[i];
        centroid_sums[centroid_idx].r += (int)pixel.r * pixel_count;
        centroid_sums[centroid_idx].g += (int)pixel.g * pixel_count;
        centroid_sums[centroid_idx].b += (int)pixel.b * pixel_count;
        centroid_counts[centroid_idx] += pixel_count;
    }

    float_t total_distance = 0;
    for (int i = 0; i < K; i++) {
        if (centroid_counts[i] == 0) {
            continue;
        }
        int num_pixels = centroid_counts[i];
        uint8_t r = (uint8_t)(centroid_sums[i].r / num_pixels);
        uint8_t g = (uint8_t)(centroid_sums[i].g / num_pixels);
        uint8_t b = (uint8_t)(centroid_sums[i].b / num_pixels);

        RGB new_centroid = {.r=r, .g=g, .b=b};
        total_distance += get_distance(&centroids[i], &new_centroid);
        centroids[i] = new_centroid;
    }
    
    return total_distance;
}

Kmeans kmeans(RGB *pixels, int img_size) {
    //count colors
    Color_Count *color_counts = NULL;
    for (int i = 0; i < img_size; i++) {
        int current = hmget(color_counts, pixels[i]);
        hmput(color_counts, pixels[i], current + 1);
    } //@todo we should sort this here to

    // randomly sample indices
    srand((unsigned int)time(NULL));
    int centroid_idxs[K];
    sample_knuth(0, hmlen(color_counts) - 1, K, centroid_idxs);

    // first assign to random centroids
    RGB *centroids = calloc(K, sizeof(RGB));
    for (int i = 0; i < K; i++) {
        // we treat the color counts as an array
        centroids[i] = color_counts[centroid_idxs[i]].key;
    }

    // assignments is an array of ints which hold the indices of the closest centroid
    int *assignments = calloc(hmlen(color_counts), sizeof(int));
    float_t diff = step_kmeans(hmlen(color_counts), color_counts, centroids, assignments);
    while (diff > DELTA_DIFF) {
        diff = step_kmeans(hmlen(color_counts), color_counts, centroids, assignments);
    }

    // create a lookup map between the color_count RGB and assignment of the centroid
    Color_Count *lookup = NULL;
    for (int i = 0; i < hmlen(color_counts); i++) {
        hmput(lookup, color_counts[i].key, assignments[i]);
    }
    printf("Finished assigning!\n");
    Kmeans kmeans = {.centroids=centroids, .lookup=lookup};
    return kmeans;
}