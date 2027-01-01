# SPDX-License-Identifier: MIT
"""Compile production C paths with deterministic substitutes for device and peer I/O."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
rdp = root / "libweston/backend-rdp"
rail = (rdp / "rdprail.c").read_text()
gl = (root / "libweston/renderer-gl/gl-renderer.c").read_text()
apps = (root / "rdprail-shell/app-list.c").read_text()
shell = (root / "rdprail-shell/shell.c").read_text()


def function(src, name):
    pos = src.index("\n" + name + "(")
    return src[src.rindex("\n", 0, pos) + 1:src.index("\n}", pos) + 2] + "\n"


def section(src, start, end):
    i = src.index(start)
    return src[i:src.index(end, i)]


code = r"""
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "graphics-retry.h"
#define FREERDP_VERSION_MAJOR 3
#define HAVE_FREERDP_GFXREDIR_H 1
#define rdp_debug_error(...) ((void)0)
#ifdef USE_WINPR
#include <winpr/string.h>
#else
#define TRUE true
typedef uint16_t WCHAR;
typedef ssize_t SSIZE_T;
static SSIZE_T ConvertUtf8ToWChar(const char *s, WCHAR *out, size_t n) {
    /* Test vector consists of ASCII or one supplementary character. */
    size_t units = *s == '!' ? 2 : strlen(s);
    if (out) {
        assert(n > units);
        out[units] = 0;
    }
    return units;
}
#endif
"""
code += function(rail, "rail_copy_appid")
code += function(apps, "is_desktop_file") + function(apps, "app_list_key_from_file")
code += r"""
struct weston_surface_rail_state {
    bool isWindowCreated, isCursor, app_id_dirty;
    char *associated_app_id;
    unsigned window_id;
    uint64_t pendingPresentation;
};
struct weston_surface { struct weston_surface_rail_state *backend_state; int compositor; };
static int scheduled, sends, icons;
static bool deliver;
#define weston_compositor_schedule_repaint(c) (++scheduled)
#define shell_surface_set_window_icon(...) (++icons)
#define app_list_associate_window_app_id(...) (++sends, deliver)
"""
code += function(rail, "invalidate_window_identity")
code += """
static void identify(struct weston_surface_rail_state *rail_state, const char *app_id) {
    static struct mock { struct { bool is_icon_set; } icon; } obj, *shsurf = &obj;
""" + section(shell, "/* A title notification", "return pid;") + """
}
typedef struct {
    uint32_t acknowledgedFrameId, currentFrameId;
    unsigned graphics_retry_count;
    bool graphics_transport_failed;
} RdpPeerContext;
"""
code += function(rail, "rdp_rail_advance_frame_ack")
code += """
static bool ack(RdpPeerContext *peer_ctx, struct weston_surface_rail_state *rail_state,
                uint32_t id) {
    struct packet { uint32_t presentId; } pkt = {id}, *presentAck = &pkt;
    bool repaint = false;
""" + section(rail, "uint64_t expected = (uint64_t)presentAck", "\n\t} else {") + """
    return repaint;
}
static int observed_delay;
static bool timer_failed;
#define wl_event_source_timer_update(t,ms) (observed_delay = (ms), timer_failed ? -1 : 0)
static void recover(RdpPeerContext *peer_ctx, bool failed, bool retryable) {
    struct { bool updateFailed, retryableFailure, isUpdatePending; } iter_data =
        {failed, retryable, true};
    struct output { bool graphics_retry_timer, graphics_retry_armed; } o = {true}, *retry_output = &o;
    struct backend { bool use_gfxredir; } backend = {true}, *b = &backend;
""" + section(rail, "if (iter_data.updateFailed) {\n\t\t\tbool retry", "if (!iter_data.updateFailed &&") + """
}
typedef int EGLint, EGLSyncKHR;
#define EGL_SYNC_NATIVE_FENCE_FD_ANDROID 1
#define EGL_SYNC_NATIVE_FENCE_ANDROID 2
#define EGL_NONE 0
#define EGL_NO_SYNC_KHR 0
#define EGL_TRUE 1
#define EGL_FALSE 0
#define wl_shm_buffer_get(x) NULL
#define linux_explicit_synchronization_send_server_error(...) ((void)0)
struct gl_renderer {
    bool has_native_fence_sync;
    int egl_display;
    int (*create_sync)(int,int,int*);
    int (*wait_sync)(int,int,int);
    int (*destroy_sync)(int,int);
    int texture_shader_y_xuxv, texture_shader_y_uv, texture_shader_y_u_v, texture_shader_xyuv;
};
struct weston_buffer { int resource; };
struct gl_surface_state {
    struct fence_surface { int acquire_fence_fd; } *surface;
    struct { struct weston_buffer *buffer; } buffer_ref;
};
static int fail, destroyed, waits;
static int create(int d, int type, int *a) {
    if (fail == 1) return 0;
    close(a[1]);
    return 1;
}
static int wait_fence(int d,int s,int flags) { waits++; return fail != 2; }
static int destroy(int d,int s) { destroyed++; return fail != 3; }
"""
code += function(gl, "ensure_surface_buffer_is_ready").replace(
    "struct weston_surface *surface", "struct fence_surface *surface")
code += """
enum { TEXTURE_Y_XUXV_WL, TEXTURE_Y_UV_WL, TEXTURE_Y_U_V_WL, TEXTURE_XYUV_WL };
struct yuv_format_descriptor { int format, input_planes, output_planes, texture_type, plane[3]; };
static struct yuv_format_descriptor yuv_formats[] = {{1,3,3,TEXTURE_Y_U_V_WL,{0,1,2}}};
struct dmabuf_attributes { int format,n_planes; };
struct mock_buf { struct dmabuf_attributes attributes; };
struct dmabuf_image { struct mock_buf *dmabuf; int *images[3], num_images, *shader; };
#define ARRAY_LENGTH(a) (sizeof(a)/sizeof((a)[0]))
#define weston_log(...) ((void)fmt)
static int releases;
#define import_dmabuf_single_plane(gr,a,p) (*(p) == fail ? NULL : (p))
#define egl_image_unref(p) (assert((p) != NULL), ++releases, 0)
"""
code += function(gl, "import_yuv_dmabuf")
code += r"""
int main(void) {
    WCHAR dst[4] = {0,0,42,43};
    assert(!rail_copy_appid("ab", dst, 2));
    assert(dst[2] == 42 && rail_copy_appid("ab", dst, 3) && dst[2] == 0);
    assert(!rail_copy_appid("", dst, 0));
#ifdef USE_WINPR
    const char *pair = "\xf0\x9f\x98\x80";
#else
    const char *pair = "!";
#endif
    assert(!rail_copy_appid(pair, dst, 2));
    assert(rail_copy_appid(pair, dst, 3) && dst[3] == 43);
    char a[64], b[64];
    assert(app_list_key_from_file(a, sizeof a, "waydroid.org.one.settings.desktop"));
    assert(app_list_key_from_file(b, sizeof b, "waydroid.org.two.settings.desktop"));
    assert(strcmp(a,b) && !strcmp(a,"waydroid.org.one.settings"));
    assert(!app_list_key_from_file(b, 3, "waydroid.org.two.settings.desktop"));
    assert(app_list_key_from_file(b, sizeof b, "org.example.Editor.desktop"));
    assert(!strcmp(b,"Editor"));

    struct weston_surface_rail_state w = {.isWindowCreated=true, .window_id=7};
    struct weston_surface surface = {&w};
    identify(&w,a);
    assert(!w.associated_app_id && sends == 1);
    deliver = true;
    identify(&w,a); identify(&w,a);
    assert(sends == 2 && !strcmp(a,w.associated_app_id));
    identify(&w,b);
    assert(sends == 3 && icons == 2 && !strcmp(b,w.associated_app_id));
    invalidate_window_identity(&surface,NULL);
    assert(scheduled == 1 && w.app_id_dirty && !w.associated_app_id);
    identify(&w,b);
    assert(sends == 4);
    free(w.associated_app_id);
    surface.backend_state = NULL;
    invalidate_window_identity(&surface,NULL);
    assert(scheduled == 1);

    RdpPeerContext peer = {.acknowledgedFrameId=UINT32_MAX-1, .currentFrameId=1};
    w.pendingPresentation = (uint64_t)UINT32_MAX+1;
    assert(!ack(&peer,&w,0));
    assert(ack(&peer,&w,UINT32_MAX) && !ack(&peer,&w,UINT32_MAX));
    assert(!rdp_rail_advance_frame_ack(&peer,2));
    assert(rdp_rail_advance_frame_ack(&peer,1));
    w.pendingPresentation = 1;
    assert(ack(&peer,&w,0) && peer.acknowledgedFrameId == 1);
    for (int i=0; i<3; i++) {
        recover(&peer,true,true);
        assert(!peer.graphics_transport_failed && observed_delay == (100 << i));
    }
    recover(&peer,true,true);
    assert(peer.graphics_transport_failed);
    peer = (RdpPeerContext){0};
    recover(&peer,true,true); recover(&peer,false,false);
    assert(peer.graphics_retry_count == 0);
    recover(&peer,true,false);
    assert(peer.graphics_transport_failed);
    peer = (RdpPeerContext){0};
    timer_failed = true;
    recover(&peer,true,true);
    assert(peer.graphics_transport_failed);

    struct gl_renderer gr = {true,0,create,wait_fence,destroy};
    struct weston_buffer buffer = {0};
    int fd[2];
    assert(pipe(fd)==0);
    struct fence_surface fs = {fd[0]};
    struct gl_surface_state gs = {&fs,{&buffer}};
    for (fail=0;fail<=3;fail++)
        assert(ensure_surface_buffer_is_ready(&gr,&gs) == (fail ? -1 : 0));
    assert(destroyed == 3 && waits == 3);
    close(fd[0]); close(fd[1]);
    fs.acquire_fence_fd = -1;
    assert(!ensure_surface_buffer_is_ready(&gr,&gs) && waits == 3);
    struct mock_buf buf = {{1,3}};
    struct dmabuf_image img = {&buf};
    for (fail=0;fail<3;fail++) {
        releases = 0;
        assert(!import_yuv_dmabuf(&gr,&img) && releases == fail);
        assert(!img.num_images && !img.images[0] && !img.images[1] && !img.images[2]);
    }
    buf.attributes.n_planes = 2;
    assert(!import_yuv_dmabuf(&gr,&img));
    buf.attributes.n_planes = 3;
    assert(import_yuv_dmabuf(&gr,&img) && img.num_images == 3);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "rdp-faults"
    flags = []
    if os.getenv("TEST_WINPR"):
        flags = ["-DUSE_WINPR", "-lwinpr3"]
    subprocess.run([*shlex.split(os.getenv("CC", "cc")), "-std=gnu11", "-I", str(rdp),
                    "-x", "c", "-", "-o", str(exe), *flags], input=code, text=True, check=True)
    subprocess.run([exe], check=True)
    print("PASS RAIL identities, reconnect, acknowledgements, retries, DMA-BUF and fences")
