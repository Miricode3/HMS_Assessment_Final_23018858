/**
  ******************************************************************************
  * @file           :serialio.h
  * @author			: Miriam Ahiaga Johnson
  * @version		: 10.0
  * @date			: 1st May 2026
  * @brief          :serialio.c header
  *
  *
  *
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 University of Staffordshire
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  * Hardware, Microcontrollers and Sensors (COMP50069)
  *
  ******************************************************************************
  */


#ifndef SERIALIO_H
#define SERIALIO_H

#include "stm32f4xx_hal.h"

/**
 * @brief Initializes USART6 for terminal communication at 115200 baud.
 */
void init_serial_io(void);

/**
 * @brief Checks if a character has been received in the UART buffer.
 * @return The received character, or 0 if no data is available.
 */
uint8_t SerialIO_Receive_Command(void);

#endif /* SERIALIO_H */
