/* SPDX-License-Identifier: MIT */
#ifndef GL_READBACK_LAYOUT_H
#define GL_READBACK_LAYOUT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static inline bool
gl_readback_valid(const void *target, size_t size, size_t stride, int w, int h)
{
	return target && w > 0 && h > 0 && (size_t)w <= SIZE_MAX / 4 &&
	       stride >= (size_t)w * 4 && (size_t)h <= size / stride;
}

static inline bool
gl_readback_texcoords(int pitch, int content_h, int content_w,
		      int x, int y, int w, int h, bool invert, float out[8])
{
	if (pitch <= 0 || content_h <= 0 || content_w <= 0 || content_w > pitch ||
	    x < 0 || y < 0 || w <= 0 || h <= 0 ||
	    w > content_w || h > content_h || x > content_w - w || y > content_h - h)
		return false;
	float x0 = (float)x / pitch, x1 = (float)(x + w) / pitch;
	float y0 = (float)y / content_h, y1 = (float)(y + h) / content_h;
	if (invert) {
		y0 = 1.0f - y0;
		y1 = 1.0f - y1;
	}
	out[0] = x0; out[1] = y0;
	out[2] = x1; out[3] = y0;
	out[4] = x1; out[5] = y1;
	out[6] = x0; out[7] = y1;
	return true;
}

static inline void
gl_readback_swap_rb(void *target, size_t stride, int w, int h)
{
	for (int y = 0; y < h; y++) {
		uint8_t *row = (uint8_t *)target + (size_t)y * stride;
		for (int x = 0; x < w; x++) {
			uint8_t *pixel = row + (size_t)x * 4;
			uint8_t tmp = pixel[0];
			pixel[0] = pixel[2];
			pixel[2] = tmp;
		}
	}
}
#endif
