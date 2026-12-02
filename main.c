#include "rand.h"
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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
const int K = 10;
const float_t DELTA_DIFF = 1;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} RGB;

typedef struct {
    RGB key;
    int value;
} Color_Count;

// typedef struct {
//     color_palette 
// } Kmeans;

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
float_t step_kmeans(int count, Color_Count *color_count, RGB *centroids, int *assignments)  {
    float_t min_distance;
    int min_dist_centroid_idx;
    float_t distance;
    for (int i = 0; i < count; i++) {
        min_dist_centroid_idx = 0;
        min_distance = FLT_MAX;
        for (int centroid_idx = 0; centroid_idx < K; centroid_idx++) {
            distance = get_distance(&color_count[i].key, &centroids[centroid_idx]);
            if (distance < min_distance) {
                min_dist_centroid_idx = centroid_idx;
                min_distance = distance;
            }
        }
        assignments[i] = min_dist_centroid_idx;
    }

    
    return 0;
}

void kmeans(RGB *pixels, int k, int img_size) {
    //count colors
    Color_Count *color_counts = NULL;
    for (int i = 0; i < img_size; i++) {
        int current = hmget(color_counts, pixels[i]);
        hmput(color_counts, pixels[i], current + 1);
    } // we should sort this here to 
    
    // for (int i = 0; i < hmlen(color_counts); i++) {
    //     RGB c = color_counts[i].key;
    //     printf("RGB(%u, %u, %u) -> %d\n", c.r, c.g, c.b, color_counts[i].value);
    // }

    // randomly sample indices
    srand((unsigned int)time(NULL));
    int centroid_idxs[k];
    sample_knuth(0, hmlen(color_counts), k, centroid_idxs);

    RGB centroids[k];
    for (int i = 0; i < k; i++) {
        // we treat the color counts as an array
        centroids[i] = color_counts[centroid_idxs[i]].key;
    }

    printf("HERE\n");
    int assignments[img_size];
    float_t diff = step_kmeans(hmlen(color_counts), color_counts, centroids, assignments);
    while (diff > DELTA_DIFF) {
        printf("diffing\n");
        diff = step_kmeans(hmlen(color_counts), color_counts, centroids, assignments);
    }
    
    
}

int main (void) { //@todo take in cli args for images
    int width, height;

    uint8_t *img = (uint8_t *)stbi_load("images/hawaii.jpg", &width, &height, NULL, 3);
    if (!img) { //@todo display image error handling
        printf("Failed to load image\n");
    }

    printf("width: %d, height: %d\n", width, height);

    RGB *pixels = (RGB *)img;
    int img_size = width * height;

    preprocess(pixels, img_size);
    // run k-means
    kmeans(pixels,K,img_size); // return color palette and lookup
    // create grid?

    int x = 10, y = 20;
    RGB p = pixels[y * width + x];

    printf("R: %u, G: %u, B: %u\n", p.r, p.g, p.b);

    stbi_write_png("output/out.png", width, height, 3, img, width * 3);
    stbi_image_free(img);

	return 0;
}
