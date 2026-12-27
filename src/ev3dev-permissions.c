// SPDX-License-Identifier: MIT
// Copyright (C) 2026 David Lechner <david@lechnology.com>
//
// Lets the ev3dev group change the attributes of a device and of the devices
// below it. udev runs this for each device, so it has to start quickly.
//
// usage: ev3dev-permissions /sys/devices/...

#include <dirent.h>
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static int status = EXIT_SUCCESS;

static void report_error(const char *name)
{
	// Files can go away at any time, for example when a sensor is unplugged.
	if (errno == ENOENT || errno == ENODEV)
		return;

	warn("%s", name);
	status = EXIT_FAILURE;
}

static void set_permissions(int dir_fd, const char *name, gid_t gid)
{
	struct stat st;
	mode_t mode;

	if (fstatat(dir_fd, name, &st, AT_SYMLINK_NOFOLLOW) < 0)
		goto error;

	// The group gets the same permissions as the user.
	mode = st.st_mode & 07777;
	mode |= (mode & S_IRWXU) >> 3;

	if (st.st_gid != gid && fchownat(dir_fd, name, -1, gid, 0) < 0)
		goto error;

	if (mode != (st.st_mode & 07777) && fchmodat(dir_fd, name, mode, 0) < 0)
		goto error;

	return;

error:
	report_error(name);
}

// Closes fd.
static void walk(int fd, const char *name, gid_t gid)
{
	struct dirent *entry;
	DIR *dir;

	dir = fdopendir(fd);
	if (!dir) {
		report_error(name);
		close(fd);
		return;
	}

	while ((entry = readdir(dir))) {
		if (entry->d_type == DT_REG) {
			set_permissions(fd, entry->d_name, gid);
		} else if (entry->d_type == DT_DIR && entry->d_name[0] != '.') {
			int child = openat(fd, entry->d_name,
					   O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);

			if (child >= 0)
				walk(child, entry->d_name, gid);
			else
				report_error(entry->d_name);
		}
	}

	closedir(dir);
}

int main(int argc, char *argv[])
{
	struct group *group;
	int fd;

	if (argc != 2)
		errx(EXIT_FAILURE, "usage: %s /sys/devices/...", argv[0]);

	group = getgrnam("ev3dev");
	if (!group)
		errx(EXIT_FAILURE, "there is no ev3dev group");

	fd = open(argv[1], O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (fd < 0)
		err(EXIT_FAILURE, "%s", argv[1]);

	walk(fd, argv[1], group->gr_gid);

	return status;
}
