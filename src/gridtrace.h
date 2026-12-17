#ifndef GRIDTRACE_H
#define GRIDTRACE_H

// Unit 0x4f8450 - 0x4f8e00: tracing a 2D line through a grid of cells, calling back for each
// cell visited (a Bresenham / voxel-walk style traversal). The names are guesses from behaviour.

typedef int (*tGridCellCallback)(int p_x, int p_y);

// Walks the cells under the segment from (p_x, p_y) along (p_dx, p_dy) in a grid of p_w x p_h cells,
// calling p_callback for each until it returns 0.
int Rasterise(float p_x, float p_y, float p_dx, float p_dy, int p_w, int p_h, tGridCellCallback p_callback);

// Clips one axis of the segment against [0, p_size]; the parametric range goes to p_min / p_max.
int ClipSpan(float p_pos, float p_dir, float p_size, float* p_min, float* p_max); // t range inside the cells along one axis. UNSURE-NAME

// Clips the segment (p_x, p_y) + t * (p_dx, p_dy), t in [0, 1], to the box [0, p_w] x [0, p_h].
int Clip(float* p_x, float* p_y, float* p_dx, float* p_dy, float p_w, float p_h);

#endif // GRIDTRACE_H
