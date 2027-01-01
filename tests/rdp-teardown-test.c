#include "config.h"

#include "zunitc/zunitc.h"

#include "../libweston/backend-rdp/rdp.c"

ZUC_TEST(rdp_teardown, activation_error_cleanup)
{
	struct weston_compositor compositor = { 0 };
	struct weston_rdprail_shell_api shell_api = { 0 };
	struct rdp_backend backend = { 0 };
	RdpPeerContext context = { 0 };
	rdpSettings *settings = freerdp_settings_new(FREERDP_SETTINGS_SERVER_MODE);
	freerdp_peer peer = { 0 };

	compositor.state = WESTON_COMPOSITOR_SLEEPING;
	backend.compositor = &compositor;
	backend.compositor_tid = rdp_get_tid();
	backend.rdprail_shell_api = &shell_api;
	backend.rdp_peer = &peer;
	context.rdpBackend = &backend;
	ZUC_ASSERT_TRUE(settings != NULL);
	context._p.settings = settings;
	peer.context = (rdpContext *)&context;
	ZUC_ASSERT_TRUE(freerdp_settings_set_bool(settings, FreeRDP_SurfaceCommandsEnabled, TRUE));
	ZUC_ASSERT_TRUE(freerdp_settings_set_bool(settings, FreeRDP_RemoteApplicationMode, TRUE));
	ZUC_ASSERT_TRUE(freerdp_settings_set_bool(settings, FreeRDP_HiDefRemoteApp, TRUE));
	ZUC_ASSERT_TRUE(freerdp_settings_set_uint32(settings, FreeRDP_DesktopWidth, 800));
	ZUC_ASSERT_TRUE(freerdp_settings_set_uint32(settings, FreeRDP_DesktopHeight, 600));
	ZUC_ASSERT_TRUE(rdp_peer_context_new(&peer, &context));
	wl_list_init(&context.item.link);
	ZUC_ASSERT_EQ(0, pthread_mutex_init(&context.loop_task_list_mutex, NULL));
	ZUC_ASSERT_TRUE(rdp_rail_peer_init(&peer, &context));

	ZUC_ASSERT_FALSE(xf_peer_activate(&peer));
	rdp_peer_context_free(&peer, &context);
	ZUC_ASSERT_FALSE(backend.rdp_peer);
	freerdp_settings_free(settings);
}
