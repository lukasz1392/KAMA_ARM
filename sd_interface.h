/*
 * sd_interface.h
 *
 *  Created on: Mar 22, 2026
 *      Author: lhuch
 */

#ifndef SD_INTERFACE_H_
#define SD_INTERFACE_H_

void prvSdTask(void *pvParameters);
void AssembleLogMSg(char *);
void AssembleFlowMSg(char *);
bool DateTimeDisplayGet(char *, uint32_t);
void ConvertAggFlowToStr(char *, uint8_t, uint64_t);
void ConvertSnToStr(char *, uint8_t, uint8_t *);
void ConvertAlarmToStr(char *, uint8_t , uint32_t);

#endif /* SD_INTERFACE_H_ */
