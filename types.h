#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <math.h>
#include <stdbool.h>

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb;

typedef struct {
    int r;
    int g;
    int b;
} rgb_sum;

typedef struct {
    rgb key;
    int value;
} color_count;

typedef struct {
    rgb         *centroids;
    color_count *lookup;
} Kmeans;

typedef struct {
    int x;
    int y;
} point;

typedef struct {
    int min_x;
    int min_y;
    int max_x;
    int max_y;
} bounding_box; // init min to INT_MAX and max to -1

// a run of border points shared with one neighbouring facet
typedef struct {
    point *points;
    int neighbour; // facet id on the other side
} path_segment;

// two facets share one path_segment; the other facet walks it reversed
typedef struct {
    path_segment *original_segment;
    int neighbour;
    bool reverse_order;
} facet_boundary_segment;

typedef struct {
    int color; // index of the color palette
    int point_count;
    point *border_points;
    int *neighbour_facets;
    bool neighbour_facet_dirty;
    bounding_box bbox;
    point *path_point;
    bool removed; // merged away by the reducer
    facet_boundary_segment *border_segments;
} facet;

typedef struct {
    int width;
    int height;
    facet *facets;
    int *facet_map; // width * height, facet id per pixel
} facet_result;

#define BITS_CHOP 2
#define K 10
#define DELTA_DIFF 1

#endif