/* SPDX-License-Identifier: MIT */
#ifndef WSLGD_SOCKET_H
#define WSLGD_SOCKET_H

#include <endian.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/posix_acl.h>
#include <linux/posix_acl_xattr.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>

/* FreeRDP sets umask 0077. Keep that mask for logs and all other sockets.
 * Only the WSLg notify module calls this, after Weston has bound wayland-0.
 * Use the Linux ACL ABI so the system image needs no additional programs. */
static int
wslgd_grant_wayland(const char *path, const char *value)
{
	const char *attr = "system.posix_acl_access";
	char pinned[64];
	struct stat st;
	unsigned long uid;
	int fd, ret;

	if (!value || !*value)
		return 0;
	if (strspn(value, "0123456789") != strlen(value))
		return -EINVAL;
	errno = 0;
	uid = strtoul(value, NULL, 10);
	if (errno || uid < 1000 || uid >= UINT32_MAX)
		return -EINVAL;
	if (uid == geteuid())
		return 0;

	/* Pin the inode before inspecting or updating it. Never follow a link
	 * placed in the shared directory or overwrite an administrator's ACL. */
	fd = open(path, O_PATH | O_CLOEXEC | O_NOFOLLOW);
	if (fd < 0)
		return -errno;
	snprintf(pinned, sizeof(pinned), "/proc/self/fd/%d", fd);
	if (fstat(fd, &st) < 0) {
		ret = -errno;
		goto out;
	}
	if (!S_ISSOCK(st.st_mode) || st.st_uid != geteuid() ||
	    (st.st_mode & 07777) != 0700) {
		ret = -EPERM;
		goto out;
	}
	if (getxattr(pinned, attr, NULL, 0) >= 0) {
		ret = -EEXIST;
		goto out;
	}
	if (errno != ENODATA) {
		ret = -errno;
		goto out;
	}

	/* Owner rwx, one named user rw, owning group and others denied. */
	const struct {
		struct posix_acl_xattr_header header;
		struct posix_acl_xattr_entry entries[5];
	} acl = {
		{ htole32(POSIX_ACL_XATTR_VERSION) },
		{
			{ htole16(ACL_USER_OBJ), htole16(7), ACL_UNDEFINED_ID },
			{ htole16(ACL_USER), htole16(6), htole32(uid) },
			{ htole16(ACL_GROUP_OBJ), 0, ACL_UNDEFINED_ID },
			{ htole16(ACL_MASK), htole16(6), ACL_UNDEFINED_ID },
			{ htole16(ACL_OTHER), 0, ACL_UNDEFINED_ID },
		},
	};

	ret = setxattr(pinned, attr, &acl, sizeof(acl), XATTR_CREATE) < 0 ? -errno : 0;
out:
	close(fd);
	return ret;
}
#endif
