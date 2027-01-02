/* SPDX-License-Identifier: MIT */
#ifndef RDP_GPU_FENCE_H
#define RDP_GPU_FENCE_H
#include <poll.h>
#include <errno.h>

enum rdp_gpu_fence_result {
	RDP_GPU_FENCE_ERROR = -1,
	RDP_GPU_FENCE_PENDING = 0,
	RDP_GPU_FENCE_READY = 1,
};

static inline int rdp_gpu_fence_status(int fd)
{
	if (fd < 0)
		return RDP_GPU_FENCE_READY;
	struct pollfd p = { .fd = fd, .events = POLLIN };
	int result;
	do {
		result = poll(&p, 1, 0);
	} while (result < 0 && errno == EINTR);
	if (result < 0 || (p.revents & (POLLERR | POLLNVAL | POLLHUP)))
		return RDP_GPU_FENCE_ERROR;
	return p.revents & POLLIN ? RDP_GPU_FENCE_READY : RDP_GPU_FENCE_PENDING;
}
#endif
