/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdint.h>
#include <unistd.h>
#include "../libweston/renderer-gl/gl-readback-layout.h"
#include "../libweston/backend-rdp/rdp-gpu-fence.h"

int main(void)
{
	float t[8];
	uint8_t pixels[24] = { 1, 2, 3, 4, 5, 6, 7, 8, 99, 99, 99, 99,
			       9, 10, 11, 12, 13, 14, 15, 16, 99, 99, 99, 99 };
	int fd[2];
	assert(gl_readback_valid(pixels, sizeof(pixels), 12, 2, 2));
	assert(!gl_readback_valid(pixels, 23, 12, 2, 2));
	assert(!gl_readback_valid(pixels, sizeof(pixels), 0, 2, 2));
	assert(!gl_readback_valid(pixels, sizeof(pixels), 7, 2, 2));
	assert(!gl_readback_valid(NULL, sizeof(pixels), 12, 2, 2));
	assert(gl_readback_texcoords(16, 8, 12, 4, 2, 8, 4, false, t));
	assert(t[0] == .25f && t[1] == .25f && t[2] == .75f && t[5] == .75f);
	assert(gl_readback_texcoords(16, 8, 12, 4, 2, 8, 4, true, t));
	assert(t[1] == .75f && t[5] == .25f);
	assert(!gl_readback_texcoords(16, 8, 12, 4, 2, 9, 4, false, t));
	assert(!gl_readback_texcoords(16, 8, 12, -1, 2, 8, 4, false, t));
	assert(!gl_readback_texcoords(16, 8, 12, 4, 2, INT32_MAX, 4, false, t));
	gl_readback_swap_rb(pixels, 12, 2, 2);
	assert(pixels[0] == 3 && pixels[2] == 1 && pixels[4] == 7 && pixels[6] == 5);
	assert(pixels[12] == 11 && pixels[14] == 9 && pixels[20] == 99 && pixels[8] == 99);
	assert(rdp_gpu_fence_status(-1) == RDP_GPU_FENCE_READY);
	assert(pipe(fd) == 0);
	assert(rdp_gpu_fence_status(fd[0]) == RDP_GPU_FENCE_PENDING);
	assert(write(fd[1], "x", 1) == 1);
	assert(rdp_gpu_fence_status(fd[0]) == RDP_GPU_FENCE_READY);
	close(fd[1]);
	assert(rdp_gpu_fence_status(fd[0]) == RDP_GPU_FENCE_ERROR);
	close(fd[0]);
	assert(rdp_gpu_fence_status(fd[0]) == RDP_GPU_FENCE_ERROR);
	return 0;
}
