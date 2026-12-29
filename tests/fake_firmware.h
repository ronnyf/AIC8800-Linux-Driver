#ifndef FAKE_FIRMWARE_H
#define FAKE_FIRMWARE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Serve `data` (exactly `size` bytes) from request_firmware(). Unlike the
 * string version, bytes stored past `size` in the backing buffer are
 * invisible to the driver - real firmware data is not NUL-terminated.
 */
void test_set_firmware_bytes(const void *data, size_t size);
/* Serve a NUL-terminated string, size = strlen(data). */
void test_set_firmware(const char *data);
/* Make request_firmware() fail with -ENOENT. */
void test_fail_firmware(void);

#ifdef __cplusplus
}
#endif

#endif /* FAKE_FIRMWARE_H */
