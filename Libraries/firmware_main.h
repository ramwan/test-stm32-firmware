#ifndef FIRMWARE_MAIN_H_
#define FIRMWARE_MAIN_H_

#include "stm32f3xx_hal.h"

#include "gcode.h"
#include "planner.h"
#include "protocol.h"
#include "ring_buffers.h"
#include "serial.h"

void loop(UART_HandleTypeDef *huart2);

#endif /* FIRMWARE_MAIN_H_ */
