#include "fake_firmware.h"
#include <linux/firmware.h>
#include <errno.h>
#include <string.h>

static const u8 *g_data;
static size_t g_size;
static int g_fail;
static struct firmware g_fw;

void test_set_firmware_bytes(const void *data, size_t size)
{
	g_data = (const u8 *)data;
	g_size = size;
	g_fail = 0;
}

void test_set_firmware(const char *data)
{
	test_set_firmware_bytes(data, strlen(data));
}

void test_fail_firmware(void)
{
	g_fail = 1;
}

int request_firmware(const struct firmware **fw, const char *name, void *dev)
{
	(void)name;
	(void)dev;
	if (g_fail || !g_data)
		return -ENOENT;
	g_fw.data = g_data;
	g_fw.size = g_size;
	*fw = &g_fw;
	return 0;
}

void release_firmware(const struct firmware *fw)
{
	(void)fw;
}
