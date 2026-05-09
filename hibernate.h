/*
 * hibernate.h
 *
 *  Created on: Aug 19, 2025
 *      Author: lhuch
 */
#include <stdint.h>
#include <stdbool.h>
#include "data_model.h"

#ifndef HIBERNATE_H_
#define HIBERNATE_H_

void hib_init(unsigned long SysClk);
void LogTime(time_struct_t *);

#endif /* HIBERNATE_H_ */
