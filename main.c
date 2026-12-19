#include <cstddef>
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

facet build_facet(int facet_idx, int facet_color_idx, int x, int y, int height, int width, bool *visited, int *stack, int *img_color_indices, int *facet_map) {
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

inline void insert_set(int *neighbour_facets, int new_facet_id) {
    bool found = false;
    for (int i = 0; i < arrlen(neighbour_facets); i++) {
        if (neighbour_facets[i] == new_facet_id) { found = true; break; }
    }
    if (!found) arrput(neighbour_facets, new_facet_id);
}

void build_facet_neighbour(int height, int width, facet *f,  int facet_id, int *facet_map) {
    int *unique_neighbour_facets = NULL;

    for (int i = 0; i < arrlen(f->border_points); i++) {
        point pt = f->border_points[i];
        if (pt.x - 1 >= 0) {
            int left_facet_id = facet_map[pt.y * width + pt.x];
            if (left_facet_id != facet_id) {
                insert_set(unique_neighbour_facets, facet_map[pt.y * width + pt.x]);
            } // just a thought, if this is a set, we could just add everything including this facet's id and just remove our facets id at the end...
        }
        
    }
    /*
     * What's right:
     - f is a facet *, so f->border_points is the right access.
     - arrlen(f->border_points) works, since stb_ds reads the length from the array header.
     - point pt = f->border_points[i] copies the struct, which is fine for reading.
     - facet_map is a flat int *, so facet_map[y * width + x] is the right indexing.
     
     Bugs:
     1. Wrong pixel for "left". You index pt.y * width + pt.x, which is the border point itself, not its left neighbour. That pixel always equals facet_id, so nothing is ever inserted. It should be pt.y * width + (pt.x - 1). Top is (pt.y - 1) * width + pt.x, and so on. The bounds checks you have (pt.x - 1 >= 0) are correct.
     2. insert_set(unique_neighbour_facets, ...) can't grow the array if it's a normal function. arrput reassigns the array pointer when it reallocates. A function receiving int * only changes its own copy, so the caller's pointer stays NULL. Same pass-by-value rule as before. Either make insert_set a macro, or take int ** and call it with &unique_neighbour_facets. Or just inline the scan-then-arrput.
     
     Smaller things:
     - You already computed left_facet_id, so insert that rather than re-indexing facet_map a second time.
     - Your thought about adding everything and removing your own id at the end works. The != facet_id check is simpler, though, and avoids the removal step.
     - The function still needs to finish by storing the result: arrfree(f->neighbour_facets); f->neighbour_facets = unique_neighbour_facets;. Otherwise the local array leaks and the facet never gets it. Then set f->neighbour_facet_dirty = false;.
     - height is unused until you add the bottom-neighbour check (pt.y + 1 < height), which is expected.
     */
}

facet_result get_facets(int height, int width, int *color_idx) {
    int img_size = height * width;
    bool *visited = calloc(img_size, sizeof(bool));
    int *stack = calloc(img_size, sizeof(int));
    int *facet_map = calloc(img_size, sizeof(int));
    facet *facets = NULL;

    for (int j = 0; j < height; j++) { 
        for (int i = 0; i < width; i++) {
            int position_idx = j * width + i;
            if (visited[position_idx]) {
                continue;
            }
            facet f = build_facet(arrlen(facets), color_idx[position_idx], i, j, height, width, visited, stack, color_idx, facet_map);
            arrput(facets, f);
        }
    }

    

    facet_result f_result = {
        .facet_map = facet_map,
        .facets = facets,
    };

    return f_result;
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

    facet_result facets = get_facets(height, width, color_idx);
    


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
