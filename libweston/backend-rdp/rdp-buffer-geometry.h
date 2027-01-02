/* SPDX-License-Identifier: MIT */
#ifndef RDP_BUFFER_GEOMETRY_H
#define RDP_BUFFER_GEOMETRY_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <limits.h>

/* Legacy RDPGFX dimensions are 16-bit and renderer strides are int. */
static inline bool
rdp_buffer_layout(int width, int height, long page, int *stride, int *size)
{
	if (width <= 0 || height <= 0 || width > UINT16_MAX ||
	    height > UINT16_MAX || page <= 0 || page > INT_MAX)
		return false;
	uint64_t row = (uint64_t)width * 4;
	uint64_t bytes = row * (uint64_t)height;
	uint64_t aligned = ((bytes + (uint64_t)page - 1) / (uint64_t)page) * (uint64_t)page;
	if (aligned > INT_MAX)
		return false;
	*stride = (int)row;
	*size = (int)aligned;
	return true;
}

/* Return the exact byte region accessible from the offset. A caller must
 * not pass the original mapping length after advancing its base pointer. */
static inline bool
rdp_buffer_region(int width, int height, size_t stride, size_t size,
		  int x, int y, int w, int h, size_t *offset)
{
	if (width <= 0 || height <= 0 || x < 0 || y < 0 || w <= 0 || h <= 0 ||
	    x > width || y > height || w > width - x || h > height - y ||
	    (size_t)width > stride / 4 || (size_t)height > size / stride)
		return false;
	*offset = (size_t)y * stride + (size_t)x * 4;
	return true;
}
#endif
