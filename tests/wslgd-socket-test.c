/* SPDX-License-Identifier: MIT */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "../compositor/wslgd-socket.h"
#include <sys/socket.h>
#include <sys/un.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s failed at %d\n", #test, __LINE__); return 1; } } while (0)

int main(void)
{
	char dir[] = "/tmp/wslgd-acl-XXXXXX";
	const char *other = geteuid() == 1002 ? "1003" : "1002";
	const char *path = "wayland-0";
	struct sockaddr_un addr = { .sun_family = AF_UNIX, .sun_path = "wayland-0" };
	struct stat st;
	struct {
		struct posix_acl_xattr_header header;
		struct posix_acl_xattr_entry entries[5];
	} acl;
	int fd;

	CHECK(!wslgd_grant_wayland(path, NULL));
	CHECK(!wslgd_grant_wayland(path, ""));
	CHECK(wslgd_grant_wayland(path, "-1") == -EINVAL);
	CHECK(wslgd_grant_wayland(path, "0") == -EINVAL);
	CHECK(wslgd_grant_wayland(path, "1002x") == -EINVAL);
	CHECK(wslgd_grant_wayland(path, "4294967295") == -EINVAL);
	CHECK(mkdtemp(dir) && !chdir(dir));
	umask(0077);
	CHECK(!symlink("missing", path));
	CHECK(wslgd_grant_wayland(path, other) == -EPERM);
	CHECK(!unlink(path));
	fd = open(path, O_CREAT | O_EXCL | O_WRONLY, 0700);
	CHECK(fd >= 0 && !close(fd));
	CHECK(wslgd_grant_wayland(path, other) == -EPERM);
	CHECK(!unlink(path));
	fd = socket(AF_UNIX, SOCK_STREAM, 0);
	CHECK(fd >= 0 && !bind(fd, (struct sockaddr *)&addr, sizeof(addr)));
	CHECK(!wslgd_grant_wayland(path, NULL));
	CHECK(!stat(path, &st) && (st.st_mode & 0777) == 0700);
	int ret = wslgd_grant_wayland(path, other);
	if (ret)
		fprintf(stderr, "ACL failed: %s\n", strerror(-ret));
	CHECK(!ret);
	CHECK(getxattr(path, "system.posix_acl_access", &acl, sizeof(acl)) == sizeof(acl));
	CHECK(le16toh(acl.entries[1].e_tag) == ACL_USER);
	CHECK(le32toh(acl.entries[1].e_id) == strtoul(other, NULL, 10));
	CHECK(le16toh(acl.entries[1].e_perm) == 6);
	CHECK(!acl.entries[2].e_perm && !acl.entries[4].e_perm);
	CHECK(wslgd_grant_wayland(path, "1004") == -EPERM);
	CHECK(!close(fd) && !unlink(path) && !chdir("/") && !rmdir(dir));
	return 0;
}
