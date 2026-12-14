#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "float.h"
#include "kmeans.h"
#include "types.h"
#include "pixel.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"

//@todo what is _t & do variables like int overflow?

bounding_box new_bbox() {
    bounding_box bbox = {.min_x = INT_MAX, .min_y = INT_MAX, .max_x = -1, .max_y = -1};
    return bbox;
}

int main (void) { //@todo take in cli args for images
    int width, height;

    uint8_t *img = (uint8_t *)stbi_load("images/hawaii.jpg", &width, &height, NULL, 3);
    if (!img) { //@todo display image error handling
        printf("Failed to load image\n");
        return 1;
    }

    printf("width: %d, height: %d\n", width, height);

    rgb *pixels = (rgb *)img;
    int img_size = width * height;

    preprocess(pixels, img_size);
    Kmeans k_means = kmeans(pixels, img_size);

    int *color_idx = calloc(img_size, sizeof(int));
    pixel_cleanup(&k_means, height, width, pixels, color_idx);

    // time to build facets
    facet f;
    f.color = color_idx[0];
    f.bbox = new_bbox();
    f.border_points = NULL;
    f.neighbour_facet_dirty = false;
    f.neighbour_facets = NULL;




    

    for (int i = 0; i < img_size; i++) {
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
