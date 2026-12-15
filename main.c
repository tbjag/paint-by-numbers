#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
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

// int get(int *array, int x, int y) { bounds checking?
//     
// }

facet build_facet(int facet_idx, int facet_color_idx, int x, int y, int height, int width, bool *visited, int *stack, int *img_color_indices, int *facet_map) {
    // int *stack = calloc(height * width, sizeof(int)); // make size of image so we never run out of room
    int stack_ptr = 0;
    stack[stack_ptr] = y * width + x;
    bounding_box bbox = new_bbox();
    point *border_pts = NULL;

    int point_count = 0;
    visited[y * width + x] = true;
    while (stack_ptr > -1) {
        int pt = stack[stack_ptr];
        stack_ptr -= 1;
        int ptx = pt % width;
        int pty = pt / width;

        visited[pty * width + ptx] = true;
        facet_map[pty * width + ptx] = facet_idx;
        point_count += 1;

        bool is_inner_pt = 
            (ptx - 1 >= 0 && img_color_indices[pty * width + ptx - 1] == facet_color_idx) &&
            (pty - 1 >= 0 && img_color_indices[(pty - 1) * width + ptx] == facet_color_idx) &&
            (ptx + 1 < width && img_color_indices[pty * width + ptx + 1] == facet_color_idx) &&
            (pty + 1 < height && img_color_indices[(pty + 1) * width + ptx] == facet_color_idx);

        if (!is_inner_pt) {
            point p = {.x = ptx, .y = pty};
            arrput(border_pts, p);
        }

        // update bounding box
        bbox.max_x = (ptx > bbox.max_x) ? ptx : bbox.max_x;
        bbox.max_y = (pty > bbox.max_y) ? pty : bbox.max_y;
        bbox.min_x = (ptx < bbox.min_x) ? ptx : bbox.min_x;
        bbox.min_y = (pty < bbox.min_y) ? pty : bbox.min_y;

        // visit direct adjacent points
        int neighbour_idx = pty * width + ptx - 1;
        if (ptx - 1 >= 0 && !visited[neighbour_idx] && img_color_indices[neighbour_idx] == facet_color_idx) {
            stack_ptr += 1;
            stack[stack_ptr] = neighbour_idx;
            visited[neighbour_idx] = true;
        }
        neighbour_idx = (pty - 1) * width + ptx;
        if (pty - 1 >= 0 && !visited[neighbour_idx] && img_color_indices[neighbour_idx] == facet_color_idx) {
            stack_ptr += 1;
            stack[stack_ptr] = neighbour_idx;
            visited[neighbour_idx] = true;
        }
        neighbour_idx = pty * width + ptx + 1;
        if (ptx + 1 < width && !visited[neighbour_idx] && img_color_indices[neighbour_idx] == facet_color_idx) {
            stack_ptr += 1;
            stack[stack_ptr] = neighbour_idx;
            visited[neighbour_idx] = true;
        }
        neighbour_idx = (pty + 1) * width + ptx;
        if (pty + 1 < height && !visited[neighbour_idx] && img_color_indices[neighbour_idx] == facet_color_idx) {
            stack_ptr += 1;
            stack[stack_ptr] = neighbour_idx;
            visited[neighbour_idx] = true;
        }
    }

    facet f = {
        .color = facet_color_idx, 
        .point_count=point_count,
        .border_points=border_pts,
        .neighbour_facets=NULL,
        .neighbour_facet_dirty=true,
        .bbox=bbox,
    };

    return f;
}

int main (void) { //@todo take in cli args for images
    int width, height;

    uint8_t *img = (uint8_t *)stbi_load("images/hawaii.jpg", &width, &height, NULL, 3);
    if (!img) { //@todo print image error handling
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

    bool *visited = calloc(img_size, sizeof(bool));
    int *stack = calloc(img_size, sizeof(int));
    int *facet_map = calloc(img_size, sizeof(int));
    
    facet f = build_facet(0, color_idx[0], 0, 0, height, width, visited, stack, color_idx, facet_map);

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
