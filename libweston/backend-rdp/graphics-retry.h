/* SPDX-License-Identifier: MIT */
#ifndef RDP_GRAPHICS_RETRY_H
#define RDP_GRAPHICS_RETRY_H

/* Zero denotes exhausted budget. Count is the number of armed retries. */
static inline unsigned int
rdp_graphics_retry_delay(unsigned int count)
{
	return count < 3 ? (100u << count) : 0;
}

#endif
