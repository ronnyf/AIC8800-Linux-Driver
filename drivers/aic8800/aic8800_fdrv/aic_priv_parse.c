#include <linux/ctype.h>
#include <linux/kernel.h>
#include <linux/string.h>

#include "aic_priv_parse.h"

unsigned int command_strtoul(const char *cp, char **endp, unsigned int base)
{
	unsigned int result = 0, value, is_neg = 0;

	if (*cp == '0') {
		cp++;
		if ((*cp == 'x') && isxdigit(cp[1])) {
			base = 16;
			cp++;
		}
		if (!base) {
			base = 8;
		}
	}
	if (!base) {
		base = 10;
	}
	if (*cp == '-') {
		is_neg = 1;
		cp++;
	}
	while (isxdigit(*cp) && (value = isdigit(*cp) ? *cp - '0' : (islower(*cp) ? toupper(*cp) : *cp) - 'A' + 10) < base) {
		result = result * base + value;
		cp++;
	}
	if (is_neg)
		result = (unsigned int)((int)result * (-1));

	if (endp)
		*endp = (char *)cp;
	return result;
}

int aic_priv_parse_efuse_usrdata(int argc, char *argv[], cmd_ef_usrdata_t *out)
{
	memset(out, 0, sizeof(*out));

	if (argc <= 1) { // read all
		out->func = 0;
		out->cnt = 3;
	} else {
		if (argc < 3)
			return -EINVAL;
		out->func = (u8_l)command_strtoul(argv[1], NULL, 10);
		out->cnt = (u8_l)command_strtoul(argv[2], NULL, 10);
		if (out->cnt > 3 ||
		    (out->func == 1 && argc < 3 + out->cnt))
			return -EINVAL;
		if (out->func == 1) {
			int idx;
			for (idx = 0; idx < out->cnt; idx++) {
				out->usrdata[idx] = (u32_l)command_strtoul(argv[3 + idx], NULL, 16);
			}
		}
	}
	return 0;
}
