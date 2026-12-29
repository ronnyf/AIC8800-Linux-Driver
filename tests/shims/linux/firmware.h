/* Test shim for <linux/firmware.h>: just enough for rwnx_cfgfile.c. */
#ifndef _TEST_LINUX_FIRMWARE_H_
#define _TEST_LINUX_FIRMWARE_H_
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;

struct firmware {
	const u8 *data;
	size_t size;
};

int request_firmware(const struct firmware **fw, const char *name, void *dev);
void release_firmware(const struct firmware *fw);

#endif /* _TEST_LINUX_FIRMWARE_H_ */
