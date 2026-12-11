#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "float.h"
#include "kmeans.h"
#include "types.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"

//@todo what is _t & do variables like int overflow?

void preprocess(RGB *pixels, int img_size) {
    for (int i = 0; i < img_size; i++) {
        pixels[i].r = pixels[i].r >> BITS_CHOP << BITS_CHOP;
        pixels[i].g = pixels[i].g >> BITS_CHOP << BITS_CHOP;
        pixels[i].b = pixels[i].b >> BITS_CHOP << BITS_CHOP;
    } 
}

void build_distance_matrix(float_t *matrix, RGB *color_palette) {
    // will take in a single array and we run manipulation to create 2D
    float_t distance;
    RGB c1, c2;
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

int rgb_equal(const RGB *a, const RGB *b) {
    if (a == NULL || b == NULL) {
        return 0;
    }
    return a->r == b->r && 
           a->g == b->g && 
           a->b == b->b;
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

void pixel_cleanup(Kmeans *k_means, int height, int width, RGB *pixels,int *color_idx){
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
    Kmeans k_means = kmeans(pixels, img_size);

    int *color_idx = calloc(img_size, sizeof(int));
    pixel_cleanup(&k_means, height, width, pixels, color_idx);

    for (int i = 0; i < img_size; i++) {
        // int idx = hmget(k_means.lookup, pixels[i]);
        // pixels[i] = k_means.centroids[idx];
        pixels[i] = k_means.centroids[color_idx[i]];
    }

    
//     int x = 10, y = 20;
//     RGB p = pixels[y * width + x];
// 
//     printf("R: %u, G: %u, B: %u\n", p.r, p.g, p.b);

    stbi_write_png("output/out.png", width, height, 3, img, width * 3);
    stbi_image_free(img);

	return 0;
}
