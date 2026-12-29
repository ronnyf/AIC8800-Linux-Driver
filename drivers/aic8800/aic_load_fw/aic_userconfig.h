#ifndef _AIC_USERCONFIG_H_
#define _AIC_USERCONFIG_H_

#include <linux/types.h>

typedef void (*aic_userconfig_set_value_fn)(char *command, char *value);

int8_t rwnx_atoi(char *value);
void aic_userconfig_parse(char *buffer, int size,
			  aic_userconfig_set_value_fn set_value);

#endif /* _AIC_USERCONFIG_H_ */
