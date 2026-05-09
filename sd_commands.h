/*
 * fat2.h
 *
 *  Created on: Dec 29, 2025
 *      Author: lhuch
 */

#ifndef SD_COMMANDS_H_
#define SD_COMMANDS_H_

bool SdOpen(void);
bool SdCheck(void);
bool SdClose(void);
bool SdMount(void);
bool SdUnmount(void);
bool SdWrite(char*, uint8_t);
bool SdOpenFile(char *);
bool ValidateFile(char *);

#endif /* SD_COMMANDS_H_ */
