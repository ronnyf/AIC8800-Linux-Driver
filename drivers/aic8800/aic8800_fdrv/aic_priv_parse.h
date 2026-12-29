#ifndef _AIC_PRIV_PARSE_H_
#define _AIC_PRIV_PARSE_H_

#include "lmac_types.h"

typedef struct
{
	u8_l func;
	u8_l cnt;
	u8_l reserved[2];
	u32_l usrdata[3]; // 3 words totally
} cmd_ef_usrdata_t;

unsigned int command_strtoul(const char *cp, char **endp, unsigned int base);
int aic_priv_parse_efuse_usrdata(int argc, char *argv[], cmd_ef_usrdata_t *out);

#endif /* _AIC_PRIV_PARSE_H_ */
