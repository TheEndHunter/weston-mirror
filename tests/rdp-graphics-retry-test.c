/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <limits.h>
#include "../libweston/backend-rdp/graphics-retry.h"

int main(void)
{
	assert(rdp_graphics_retry_delay(0) == 100);
	assert(rdp_graphics_retry_delay(1) == 200);
	assert(rdp_graphics_retry_delay(2) == 400);
	assert(rdp_graphics_retry_delay(3) == 0);
	assert(rdp_graphics_retry_delay(UINT_MAX) == 0);
	return 0;
}
