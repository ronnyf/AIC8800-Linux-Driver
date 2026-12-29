#include <linux/kernel.h>
#include <linux/string.h>

#include "aicwf_debug.h"
#include "aic_userconfig.h"

/* Parser state */
#define INIT 0
#define CMD 1
#define PRINT 2
#define GET_VALUE 3

int8_t rwnx_atoi(char *value){
	int len = 0;
	int i = 0;
	int8_t result = 0;
	int8_t signal = 1;

	len = strlen(value);
	//printk("%s len:%d \r\n", __func__, len);

	for(i = 0;i < len ;i++){
		if(i == 0 && value[0] == '-'){
			signal = -1;
			continue;
		}

		result = result * 10;
		if(value[i] >= 48 && value[i] <= 57){
			result += value[i] - 48;
		}else{
			result = 0;
			break;
		}
	}

	result = result * signal;
	//printk("%s result:%d \r\n", __func__, result);

	return result;
}

void aic_userconfig_parse(char *buffer, int size,
			  aic_userconfig_set_value_fn set_value){
    int i = 0;
	int parse_state = 0;
	char command[30];
	char value[100];
	int char_counter = 0;

	memset(command, 0, 30);
	memset(value, 0, 100);

    for(i = 0; i < size; i++){

		//Send command or print nvram log when char is \r or \n
		if(buffer[i] == 0x0a || buffer[i] == 0x0d){
			if(command[0] != 0 && value[0] != 0){
				if(parse_state == PRINT){
					AICWFDBG(LOGINFO, "%s:%s\r\n", __func__, value);
				}else if(parse_state == GET_VALUE){
					set_value(command, value);
				}
			}
			//Reset command value and char_counter
			memset(command, 0, 30);
			memset(value, 0, 100);
			char_counter = 0;
			parse_state = INIT;
			continue;
		}

		//Switch parser state
		if(parse_state == INIT){
			if(buffer[i] == '#'){
				parse_state = PRINT;
				continue;
			}else if(buffer[i] == 0x0a || buffer[i] == 0x0d){
				parse_state = INIT;
				continue;
			}else{
				parse_state = CMD;
			}
		}

		//Fill data to command and value
		if(parse_state == PRINT){
			command[0] = 0x01;
			if (char_counter < sizeof(value) - 1)
				value[char_counter++] = buffer[i];
		}else if(parse_state == CMD){
			if(command[0] != 0 && buffer[i] == '='){
				parse_state = GET_VALUE;
				char_counter = 0;
				continue;
			}
			if (char_counter < sizeof(command) - 1)
				command[char_counter++] = buffer[i];
		}else if(parse_state == GET_VALUE){
			if (char_counter < sizeof(value) - 1)
				value[char_counter++] = buffer[i];
		}
	}


}
