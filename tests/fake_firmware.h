#ifndef FAKE_FIRMWARE_H
#define FAKE_FIRMWARE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Serve `data` (NUL-terminated) from request_firmware(). */
void test_set_firmware(const char *data);
/* Make request_firmware() fail with -ENOENT. */
void test_fail_firmware(void);

#ifdef __cplusplus
}
#endif

#endif /* FAKE_FIRMWARE_H */
