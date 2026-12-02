#include "rand.h"
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "float.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"

//@todo what is _t & do variables like int overflow?
const uint8_t BITS_CHOP = 2;
#define K 10
const float_t DELTA_DIFF = 1;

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
    RGB     *centroids;
    Color_Count lookup;
} Kmeans;

void preprocess(RGB *pixels, int img_size) {
    for (int i = 0; i < img_size; i++) {
        pixels[i].r = pixels[i].r >> BITS_CHOP << BITS_CHOP;
        pixels[i].g = pixels[i].g >> BITS_CHOP << BITS_CHOP;
        pixels[i].b = pixels[i].b >> BITS_CHOP << BITS_CHOP;
    } 
}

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

    RGB centroids[K];
    for (int i = 0; i < K; i++) {
        // we treat the color counts as an array
        centroids[i] = color_counts[centroid_idxs[i]].key;
    }
    
    int *assignments = calloc(hmlen(color_counts), sizeof(int));
    float_t diff = step_kmeans(hmlen(color_counts), color_counts, centroids, assignments);
    while (diff > DELTA_DIFF) {
        diff = step_kmeans(hmlen(color_counts), color_counts, centroids, assignments);
    }
    
    Color_Count *lookup = NULL;
    for (int i = 0; i < hmlen(color_counts); i++) {
        hmput(lookup, color_counts[i].key, assignments[i]);
    }
    printf("Finished assigning!\n");
    Kmeans kmeans = {.centroids=centroids, .lookup=*lookup};
    return kmeans;
}

int main (void) { //@todo take in cli args for images
    int width, height;

    uint8_t *img = (uint8_t *)stbi_load("images/hawaii.jpg", &width, &height, NULL, 3);
    if (!img) { //@todo display image error handling
        printf("Failed to load image\n");
        return 1;
    }

    printf("width: %d, height: %d\n", width, height);

    RGB *pixels = (RGB *)img;
    int img_size = width * height;

    preprocess(pixels, img_size);
    // run k-means
    kmeans(pixels, img_size); // return color palette and lookup


//     int x = 10, y = 20;
//     RGB p = pixels[y * width + x];
// 
//     printf("R: %u, G: %u, B: %u\n", p.r, p.g, p.b);

    stbi_write_png("output/out.png", width, height, 3, img, width * 3);
    stbi_image_free(img);

	return 0;
}
