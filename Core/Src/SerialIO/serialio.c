/**
  ******************************************************************************
  * @file           : serialio.c
  * @author			: Miriam Ahiaga Johnson
  * @version		: 10.0
  * @date			: 1st May 2026
  * @brief          :configuring the terminal and serial to printf on the screen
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

#include "serialio.h"
#include <stdio.h>
/*------------------Definition--------------------------*/
extern UART_HandleTypeDef huart6;

/**
 * @brief Configures USART6 and redirects stdout to UART.
 */
void init_serial_io(void) {
    // 1. Enable Clocks
    __HAL_RCC_USART6_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    //  @brief Configure GPIO Pins for Alternate Function (for USART6)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF8_USART6;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    // @brief Configure UART Parameters
    huart6.Instance = USART6;
    huart6.Init.BaudRate = 115200;
    huart6.Init.WordLength = UART_WORDLENGTH_8B;
    huart6.Init.StopBits = UART_STOPBITS_1;
    huart6.Init.Parity = UART_PARITY_NONE;
    huart6.Init.Mode = UART_MODE_TX_RX;
    huart6.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart6.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart6);

    // @brief stdout to ensure immediate printing
    setvbuf(stdout, NULL, _IONBF, 0);
}

/**
 * @brief Retargets the C library printf function to the USART.
 */
int __io_putchar(int ch) {
    HAL_UART_Transmit(&huart6, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
}

/**
 * @brief Non-blocking check for received UART data.
 */
uint8_t SerialIO_Receive_Command(void) {
    uint8_t ch = 0;
    // Check the Receive Data Not Empty flag
    if (__HAL_UART_GET_FLAG(&huart6, UART_FLAG_RXNE)) {
        HAL_UART_Receive(&huart6, &ch, 1, 10);
    }
    return ch;
}
