#include "config.h"

#include "zunitc/zunitc.h"

#include "../libweston/backend-rdp/rdp.c"

#if FREERDP_VERSION_MAJOR >= 3
ZUC_TEST(rdp_teardown, single_display_capabilities)
{
	struct weston_rdprail_shell_api api = { 0 };
	struct rdp_backend backend = { .rdprail_shell_api = &api };
	RdpPeerContext ctx = { .rdpBackend = &backend };
	freerdp_peer peer = { 0 };
	rdpSettings *s = freerdp_settings_new(FREERDP_SETTINGS_SERVER_MODE);

	ZUC_ASSERT_TRUE(s != NULL);
	ctx._p.settings = s;
	peer.context = (rdpContext *)&ctx;
	ZUC_ASSERT_TRUE(freerdp_settings_set_bool(s, FreeRDP_HiDefRemoteApp, TRUE));
	ZUC_ASSERT_TRUE(freerdp_settings_set_bool(s, FreeRDP_SupportMonitorLayoutPdu, TRUE));
	ZUC_ASSERT_TRUE(freerdp_settings_set_uint32(s, FreeRDP_MonitorCount, 0));
	ZUC_ASSERT_TRUE(xf_peer_capabilities(&peer));
	ZUC_ASSERT_TRUE(freerdp_settings_get_bool(s, FreeRDP_SupportMonitorLayoutPdu));
	backend.vsock_listener = true;
	ZUC_ASSERT_TRUE(freerdp_settings_set_uint32(s, FreeRDP_MonitorCount, 1));
	ZUC_ASSERT_TRUE(xf_peer_capabilities(&peer));
	ZUC_ASSERT_TRUE(freerdp_settings_get_bool(s, FreeRDP_SupportMonitorLayoutPdu));
	ZUC_ASSERT_TRUE(freerdp_settings_set_uint32(s, FreeRDP_MonitorCount, 0));
	setenv("WSLG_SEND_SYNTHETIC_MONITOR", "1", 1);
	ZUC_ASSERT_TRUE(xf_peer_capabilities(&peer));
	ZUC_ASSERT_TRUE(freerdp_settings_get_bool(s, FreeRDP_SupportMonitorLayoutPdu));
	unsetenv("WSLG_SEND_SYNTHETIC_MONITOR");
	ZUC_ASSERT_TRUE(xf_peer_capabilities(&peer));
	ZUC_ASSERT_FALSE(freerdp_settings_get_bool(s, FreeRDP_SupportMonitorLayoutPdu));
	freerdp_settings_free(s);
}
#endif

ZUC_TEST(rdp_teardown, activation_error_cleanup)
{
	struct weston_compositor compositor = { 0 };
	struct rdp_output output = { .graphics_retry_armed = true };
	struct weston_rdprail_shell_api shell_api = { 0 };
	struct rdp_backend backend = { 0 };
	RdpPeerContext context = { 0 };
	rdpSettings *settings = freerdp_settings_new(FREERDP_SETTINGS_SERVER_MODE);
	freerdp_peer peer = { 0 };

	compositor.state = WESTON_COMPOSITOR_SLEEPING;
	wl_list_init(&backend.output_list);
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
	wl_list_insert(&backend.output_list, &output.link);
	rdp_peer_context_free(&peer, &context);
	ZUC_ASSERT_FALSE(backend.rdp_peer);
	ZUC_ASSERT_FALSE(output.graphics_retry_armed);
	wl_list_remove(&output.link);
	freerdp_settings_free(settings);
}

#if FREERDP_VERSION_MAJOR >= 3 && HAVE_OPENSSL
ZUC_TEST(rdp_teardown, local_vsock_negotiation)
{
	struct rdp_backend backend = { 0 };
	int pair[2];
	freerdp_peer *peer;
	rdpSettings *settings;
	/* TPKT and X.224 connection request without extended negotiation. */
	const uint8_t request[] = { 3, 0, 0, 11, 6, 0xe0, 0, 0, 0, 0, 0 };
	uint8_t reply[64];

	ZUC_ASSERT_TRUE(rdp_prepare_credentials(&backend, true));
	ZUC_ASSERT_TRUE(using_session_tls(&backend));
	ZUC_ASSERT_EQ(0, socketpair(AF_UNIX, SOCK_STREAM, 0, pair));
	peer = freerdp_peer_new(pair[0]);
	ZUC_ASSERT_TRUE(peer != NULL);
	peer->local = TRUE;
	ZUC_ASSERT_TRUE(freerdp_peer_context_new(peer));
	settings = peer->context->settings;
	ZUC_ASSERT_TRUE(rdp_configure_peer_security(&backend, settings));
	ZUC_ASSERT_TRUE(peer->Initialize(peer));
	ZUC_ASSERT_TRUE(freerdp_settings_get_bool(settings, FreeRDP_RdpSecurity));
	ZUC_ASSERT_EQ((ssize_t)sizeof(request), write(pair[1], request, sizeof(request)));
	ZUC_ASSERT_TRUE(peer->CheckFileDescriptor(peer));
	ZUC_ASSERT_TRUE(recv(pair[1], reply, sizeof(reply), MSG_DONTWAIT) >= 11);
	ZUC_ASSERT_EQ(0xd0, reply[5]);

	freerdp_peer_context_free(peer);
	freerdp_peer_free(peer);
	close(pair[1]);
	free(backend.server_cert_content);
	free(backend.server_key_content);
}
#endif

#include "../libweston/pixman-copy-validation.h"

ZUC_TEST(rdp_teardown, incomplete_peer_context)
{
	freerdp_peer peer = { 0 };
	RdpPeerContext context = { 0 };

	/* ContextFree can run before Weston has installed its backend. */
	rdp_peer_context_free(&peer, &context);
	rdp_peer_context_free(&peer, NULL);
}

ZUC_TEST(rdp_teardown, pixman_readback_target)
{
	uint32_t buffer[16] = { 0 };

	ZUC_ASSERT_TRUE(pixman_copy_target_valid(buffer, sizeof(buffer), 16, 4, 4));
	ZUC_ASSERT_FALSE(pixman_copy_target_valid(buffer, sizeof(buffer), 12, 4, 4));
	ZUC_ASSERT_FALSE(pixman_copy_target_valid(buffer, sizeof(buffer), 17, 4, 4));
	ZUC_ASSERT_FALSE(pixman_copy_target_valid(buffer, sizeof(buffer)-1, 16, 4, 4));
	ZUC_ASSERT_FALSE(pixman_copy_target_valid(buffer, SIZE_MAX, (size_t)INT_MAX+1, 4, 4));
	ZUC_ASSERT_FALSE(pixman_copy_target_valid((char *)buffer+1, sizeof(buffer)-1, 16, 4, 3));
	ZUC_ASSERT_FALSE(pixman_copy_target_valid(NULL, sizeof(buffer), 16, 4, 4));
	ZUC_ASSERT_FALSE(pixman_copy_target_valid(buffer, sizeof(buffer), 16, 4, 0));
}

#include "../libweston/backend-rdp/rdp-buffer-geometry.h"
ZUC_TEST(rdp_teardown, buffer_geometry_bounds)
{
	int stride, size;
	size_t offset;
	ZUC_ASSERT_TRUE(rdp_buffer_layout(1024, 1024, 4096, &stride, &size));
	ZUC_ASSERT_EQ(4096, stride);
	ZUC_ASSERT_EQ(4194304, size);
	ZUC_ASSERT_TRUE(rdp_buffer_region(1024, 1024, stride, size, 1023, 1023, 1, 1, &offset));
	ZUC_ASSERT_EQ((size_t)size - 4, offset);
	ZUC_ASSERT_FALSE(rdp_buffer_region(1024, 1024, stride, size, 1023, 1023, 2, 1, &offset));
	ZUC_ASSERT_FALSE(rdp_buffer_layout(INT_MAX, INT_MAX, 4096, &stride, &size));
	ZUC_ASSERT_FALSE(rdp_buffer_layout(65535, 65535, 4096, &stride, &size));
	ZUC_ASSERT_FALSE(rdp_buffer_layout(1024, 1024, -1, &stride, &size));
}
