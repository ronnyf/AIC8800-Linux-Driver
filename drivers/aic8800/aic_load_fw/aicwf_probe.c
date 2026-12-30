#include <linux/stddef.h>
#include <linux/string.h>

#include "aicwf_probe.h"

int aicwf_probe_errno(int ret, int ble_scan_testmode)
{
	/* BLE scan testmodes deliberately hand off to the BLE firmware. */
	if (ret == -1 && ble_scan_testmode)
		return -ENODEV;

	return ret < -1 ? ret : -EIO;
}

static int aicwf_hex_digit(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

int aicwf_parse_pairing_ids(const char *ids, u32 *out, int capacity)
{
	size_t len, pos = 0;
	int count = 0;

	if (!ids || !out || !capacity)
		return 0;

	len = strlen(ids);
	if (len && ids[len - 1] == '\n')
		len--;
	while (pos < len && count < AICWF_PAIRING_IDS_MAX &&
	       count < capacity) {
		u32 value = 0;
		int i;

		if (len - pos < 4)
			return 0;
		for (i = 0; i < 4; i++) {
			int digit = aicwf_hex_digit(ids[pos + i]);

			if (digit < 0)
				return 0;
			value = (value << 4) | digit;
		}
		out[count++] = value;
		pos += 4;
		if (pos == len)
			break;
		if (ids[pos] != ',')
			return 0;
		pos++;
		if (pos == len)
			return 0;
	}

	return count;
}
