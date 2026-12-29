#ifndef _RWNX_USERCONFIG_H_
#define _RWNX_USERCONFIG_H_

typedef void (*rwnx_userconfig_set_value_fn)(char *command, char *value);

int rwnx_atoi(char *value);
int rwnx_atoi2(char *value, int c_len);
void rwnx_userconfig_parse(char *buffer, int size,
			   rwnx_userconfig_set_value_fn set_value);
void rwnx_userconfig_parse_8800d80x2(char *buffer, int size,
					     rwnx_userconfig_set_value_fn set_value);

#endif /* _RWNX_USERCONFIG_H_ */
