/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "SafeSave.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#include <vector>

#include <Entry.h>
#include <File.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Path.h>
#include <String.h>
#include <fs_attr.h>


// Writes all of data to fd, retrying after interruptions.
static status_t
write_all(int fd, const void* data, size_t length)
{
	const char* bytes = (const char*)data;
	size_t written = 0;
	while (written < length) {
		ssize_t result = write(fd, bytes + written, length - written);
		if (result < 0) {
			if (errno == EINTR)
				continue;
			return errno;
		}
		written += result;
	}
	return B_OK;
}


// Copies the attributes (file type, icon, Tracker information...) of one
// file to another. Attributes that can't be copied are skipped.
static void
copy_attributes(const char* from, const char* to)
{
	BNode source(from);
	BNode target(to);
	if (source.InitCheck() != B_OK || target.InitCheck() != B_OK)
		return;

	char name[B_ATTR_NAME_LENGTH];
	std::vector<char> buffer;
	source.RewindAttrs();
	while (source.GetNextAttrName(name) == B_OK) {
		attr_info info;
		if (source.GetAttrInfo(name, &info) != B_OK || info.size < 0)
			continue;
		buffer.resize(info.size + 1);
		ssize_t bytesRead = source.ReadAttr(name, info.type, 0, &buffer[0],
			info.size);
		if (bytesRead < 0)
			continue;
		target.WriteAttr(name, info.type, 0, &buffer[0], bytesRead);
	}
}


static void
set_type(const char* path, const char* mimeType)
{
	if (mimeType == NULL)
		return;
	BNode node(path);
	BNodeInfo nodeInfo(&node);
	if (nodeInfo.InitCheck() == B_OK)
		nodeInfo.SetType(mimeType);
}


// The old way: empty the file, then write. Only used when the folder
// doesn't allow a temporary file.
static status_t
write_in_place(const char* path, const void* data, size_t length,
	const char* mimeType)
{
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;

	ssize_t written = file.Write(data, length);
	if (written < 0)
		return written;
	if ((size_t)written != length)
		return B_IO_ERROR;
	file.Sync();
	file.Unset();

	set_type(path, mimeType);
	return B_OK;
}


status_t
save_file_safely(const char* path, const void* data, size_t length,
	const char* mimeType)
{
	// When path is a symbolic link, the file it points to is replaced,
	// not the link itself.
	BEntry entry(path, true);
	BPath target;
	status_t status = entry.InitCheck();
	if (status == B_OK)
		status = entry.GetPath(&target);
	BPath folder;
	if (status == B_OK)
		status = target.GetParent(&folder);
	if (status != B_OK)
		return status;

	bool exists = entry.Exists();

	// The temporary file must be in the same folder: only there can it
	// replace the old file in one step. The name starts with a dot, so
	// Tracker doesn't show it.
	BString temporary;
	int fd = -1;
	for (int attempt = 0; attempt < 100; attempt++) {
		temporary.SetToFormat("%s/.BeMarkDown-%ld-%d.tmp", folder.Path(),
			(long)getpid(), attempt);
		// New files get the usual permissions (0666 minus the umask).
		fd = open(temporary.String(), O_WRONLY | O_CREAT | O_EXCL, 0666);
		if (fd >= 0 || errno != EEXIST)
			break;
	}
	if (fd < 0) {
		status = errno;
		if (status == EACCES || status == EROFS || status == EPERM)
			return write_in_place(target.Path(), data, length, mimeType);
		return status;
	}

	status = write_all(fd, data, length);
	// Make sure the data is really on the disk before replacing the file.
	if (status == B_OK && fsync(fd) != 0)
		status = errno;
	if (close(fd) != 0 && status == B_OK)
		status = errno;

	if (status == B_OK && exists) {
		struct stat original;
		if (stat(target.Path(), &original) == 0)
			chmod(temporary.String(), original.st_mode & 07777);
		copy_attributes(target.Path(), temporary.String());
	}
	if (status == B_OK)
		set_type(temporary.String(), mimeType);

	// The single step: the new file takes the old one's name.
	if (status == B_OK && rename(temporary.String(), target.Path()) != 0)
		status = errno;

	if (status != B_OK)
		unlink(temporary.String());
	return status;
}
