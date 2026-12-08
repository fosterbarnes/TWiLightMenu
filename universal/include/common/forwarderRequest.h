/* SPDX-License-Identifier: MIT
 * Shared by the native 3DS sender and TWiLight's DS-side receiver. */
#ifndef TWL_FORWARDER_REQUEST_H
#define TWL_FORWARDER_REQUEST_H

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#define TWL_FORWARDER_PATH "sd:/_nds/TWiLightMenu/forwarder.dat"
#define TWL_FORWARDER_MAGIC "TWLF1\n"
#define TWL_FORWARDER_MAX_PATH 255

typedef enum {
	TWL_FORWARDER_NONE,
	TWL_FORWARDER_READY,
	TWL_FORWARDER_INVALID,
	TWL_FORWARDER_IO_ERROR
} TwlForwarderStatus;

static inline int validForwarderPath(const char *path) {
	const size_t length = strlen(path);
	if (length < 9 || length > TWL_FORWARDER_MAX_PATH || strncmp(path, "sd:/", 4)) {
		return 0;
	}
	const char *component = path + 4;
	for (const char *p = component; ; p++) {
		const unsigned char c = (unsigned char)*p;
		if (!c || c == '/') {
			const size_t size = (size_t)(p - component);
			if (!size || (size == 1 && component[0] == '.')
				|| (size == 2 && component[0] == '.' && component[1] == '.')) return 0;
			if (!c) break;
			component = p + 1;
		} else if (c < 32 || c == 127 || strchr("\\:*?\"<>|", c)) {
			return 0;
		}
	}
	if (strlen(component) <= 4) return 0;
	const char *ext = path + length - 4;
	return ext[0] == '.' && tolower((unsigned char)ext[1]) == 'n'
		&& tolower((unsigned char)ext[2]) == 'd' && tolower((unsigned char)ext[3]) == 's';
}

/* A path is UTF-8 bytes, without a BOM, newline, or terminating NUL on disk. */
static inline int readForwarderPath(FILE *file, char *path) {
	const size_t size = fread(path, 1, TWL_FORWARDER_MAX_PATH + 1, file);
	if (ferror(file) || !size || size > TWL_FORWARDER_MAX_PATH
		|| memchr(path, '\0', size)) return 0;
	path[size] = '\0';
	return validForwarderPath(path);
}

static inline TwlForwarderStatus takeForwarderRequest(const char *filename, char *path) {
	FILE *file = fopen(filename, "rb");
	if (!file) return errno == ENOENT ? TWL_FORWARDER_NONE : TWL_FORWARDER_IO_ERROR;
	char magic[sizeof(TWL_FORWARDER_MAGIC) - 1];
	const int valid = fread(magic, 1, sizeof(magic), file) == sizeof(magic)
		&& !memcmp(magic, TWL_FORWARDER_MAGIC, sizeof(magic)) && readForwarderPath(file, path);
	const int readError = ferror(file);
	const int closeError = fclose(file);
	/* Consume rejected requests as well. Never launch when consumption fails. */
	if (remove(filename) || readError || closeError) return TWL_FORWARDER_IO_ERROR;
	return valid ? TWL_FORWARDER_READY : TWL_FORWARDER_INVALID;
}

static inline int writeForwarderRequest(const char *filename, const char *temporary,
	const char *path) {
	if (!validForwarderPath(path)) return 0;
	FILE *file = fopen(temporary, "wb");
	if (!file) return 0;
	const size_t length = strlen(path);
	const int written = fwrite(TWL_FORWARDER_MAGIC, 1, sizeof(TWL_FORWARDER_MAGIC) - 1, file)
		== sizeof(TWL_FORWARDER_MAGIC) - 1 && fwrite(path, 1, length, file) == length;
	const int closeError = fclose(file);
	if (!written || closeError) {
		remove(temporary);
		return 0;
	}
	if (remove(filename) && errno != ENOENT) return 0;
	return rename(temporary, filename) == 0;
}

#endif
