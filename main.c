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
#include <stb_image.h>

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

void build_distance_matrix(float_t *matrix, Color_Count *color_palette) {
    // will take in a single array and we run manipulation to create 2D
    int size = hmlen(color_palette);
    float_t distance;
    RGB c1, c2;
    for (int j = 0; j < size; j++) {
        for (int i = 0; i < size; i++) {
            c1 = color_palette[j].key;
            c2 = color_palette[i].key;
            distance = get_distance(&c1, &c2);
            matrix[i * size + j] = distance;
            matrix[j * size + i] = distance;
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


void strip_pixel(uint8_t *idx, int height, int width, float_t *matrix) {
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            int cur = idx[y * width + x];
            int top = idx[(y - 1) * width + x];
            int bottom = idx[(y + 1) * width + x];
            int left = idx[y * width + x -1];
            int right = idx[y * width + x + 1];

            if (cur != top && cur != bottom && cur != left && cur != right) {
                // do nothing
            } else if (cur != top && cur != bottom) {
                if (matrix[cur * K + top] < matrix[cur * K + bottom]) {
                    idx[y * width + x] = top;
                } else {
                    idx[y * width + x] = bottom;
                }
            } else if (cur != left && cur != right) {
                if (matrix[cur * K + left] < matrix[cur * K + right]) {
                    idx[y * width + x] = left;
                } else {
                    idx[y * width + x] = right;
                }
            }
        }
    }
        
}

void pixel_cleanup(Color_Count *color_palette){
    // create distance matrix
    int color_palette_size = hmlen(color_palette_size);
    float_t *distance_matrix = calloc(color_palette_size * color_palette_size, sizeof(float_t));
    build_distance_matrix(distance_matrix, color_palette);

    // have to build a map of 
    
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

    for (int i = 0; i < img_size; i++) {
        int idx = hmget(k_means.lookup, pixels[i]);
        pixels[i] = k_means.centroids[idx];
    }

    
//     int x = 10, y = 20;
//     RGB p = pixels[y * width + x];
// 
//     printf("R: %u, G: %u, B: %u\n", p.r, p.g, p.b);

    stbi_write_png("output/out.png", width, height, 3, img, width * 3);
    stbi_image_free(img);

	return 0;
}
