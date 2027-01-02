/* SPDX-License-Identifier: MIT */
#ifndef PIXMAN_COPY_VALIDATION_H
#define PIXMAN_COPY_VALIDATION_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <limits.h>

/* Pixman accepts an int byte stride and requires word-aligned rows. */
static inline bool
pixman_copy_target_valid(const void *target, size_t size, size_t stride,
                         int width, int height)
{
	return target && (uintptr_t)target % 4 == 0 &&
	       width > 0 && height > 0 &&
	       stride > 0 && stride <= INT_MAX && stride % 4 == 0 &&
	       (size_t)width <= stride / 4 &&
	       (size_t)height <= size / stride;
}
#endif
