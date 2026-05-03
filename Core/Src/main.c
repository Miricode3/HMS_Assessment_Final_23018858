/**
  ******************************************************************************
  * @file           : main.c
  * @author			: Miriam Ahiaga Johnson
  * @version		: 10.0
  * @date			: 1st May 2026
  * @brief          :An attempt of my blinds system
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


/* Definitions ---------------------------------------------------------------*/

#define GREEN_LED_PIN          GPIO_PIN_12
#define ORANGE_LED_PIN         GPIO_PIN_13
#define RED_LED_PIN            GPIO_PIN_14
#define BLUE_LED_PIN           GPIO_PIN_15
#define LED_PORT               GPIOD

#define USER_BUTTON_PIN /**blue button**/       GPIO_PIN_0
#define BUTTON_PORT            GPIOA

#define MOTOR_CONTROLLER       htim9
#define LIGHT_SENSOR           hadc1
#define MOTOR_CHANNEL          TIM_CHANNEL_1

/* --- Readable Control Macros --- */
#define TURN_ON(pin)           (LED_PORT->ODR |= (pin))
#define TURN_OFF(pin)          (LED_PORT->ODR &= ~(pin))
#define CLEAR_ALL_LEDS()       (LED_PORT->ODR &= ~(0xF << 12))
#define SET_MOTOR_POSITION(p)  __HAL_TIM_SET_COMPARE(&MOTOR_CONTROLLER, MOTOR_CHANNEL, (p))


#include "SerialIO/serialio.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include "main.h"
#include "stm32f4xx_hal.h"


/* --- Configuration Variables for pwm --- */
float maximumIntensityVoltage = 3.0f;
float minimumIntensityVoltage = 0.5f;
float dampingSeconds = 1.0f;
int userSceneTargetAngle = 90;
int configurationIsComplete = 0;

/* --- Operation Variables --- */
float currentLightPercentage = 0.0f;
float currentTargetAngle = 0.0f;
float currentActualAngle = 0.0f;

/**
 * @brief Going through different states (5)
 */
typedef enum {
    INITIAL_STATE,
    AUTONOMOUS_STATE,
    MANUAL_STATE,
    SCENE_STATE,
    ERROR_STATE
} SystemState_t;

volatile SystemState_t currentState = INITIAL_STATE;

/* --- External equipment --- */
TIM_HandleTypeDef MOTOR_CONTROLLER;
ADC_HandleTypeDef LIGHT_SENSOR;

/* --- Functions to run the code --- */
void Configure_System_Clock(void);
void Initialize_Status_LEDs_and_Buttons(void);
void Initialize_Blind_Motor_Timer(void);
void Initialize_Light_Sensing_Hardware(void);
static void program_loop(void);
void Get_Line_From_Terminal(char *buffer, int maximumLength);

/**
 * @brief  The application entry point, the program loop will run here
 * and the states will be inputted in the terminal thanks to the serial.
 * @retval int
 */
int main(void) {
    HAL_Init();

    Configure_System_Clock();
    Initialize_Status_LEDs_and_Buttons();
    Initialize_Blind_Motor_Timer();
    Initialize_Light_Sensing_Hardware();

    init_serial_io();

    printf("\r\n\033[1;32m[SYSTEM] All hardware components online. Starting...\033[0m\r\n");

    while (1) {
        program_loop();
    }
}

/*@brief Terminal Input Logic  */
void Get_Line_From_Terminal(char *buffer, int maximumLength) {
    int index = 0;
    while (index < maximumLength - 1) {
        uint8_t character = SerialIO_Receive_Command();
        if (character != 0) {
            if (character == '\r' || character == '\n') {
                buffer[index] = '\0';
                printf("\r\n");
                break;
            } else if (character == 8 && index > 0) { // Backspace
                index--;
                printf("\b \b");
            } else {
                buffer[index++] = character;
                printf("%c", character);
            }
        }
    }
}

/* --- @brief Code for the states the servo will go through --- */
static void program_loop(void) {
    static SystemState_t lastState = -1;

    switch (currentState) {
        case INITIAL_STATE:
            CLEAR_ALL_LEDS();
            TURN_ON(ORANGE_LED_PIN);
            if (configurationIsComplete == 0) {
                char inputBuffer[32];
                printf("\r\n\033[1;43;30m ===================================== \033[0m\r\n");
                printf("\033[1;43;30m      CONFIGURATION INITIALISED ACTIVE      \033[0m\r\n");
                printf("\033[1;43;30m ===================================== \033[0m\r\n");

                printf("\033[0;96mEnter Max Intensity (V): \033[0m");
                Get_Line_From_Terminal(inputBuffer, 32);
                maximumIntensityVoltage = atof(inputBuffer);

                if (maximumIntensityVoltage <= 0.0f || maximumIntensityVoltage > 3.3f) {
                    currentState = ERROR_STATE;
                    return;
                }

                printf("\033[0;96mEnter Min Intensity (V): \033[0m");
                Get_Line_From_Terminal(inputBuffer, 32);
                minimumIntensityVoltage = atof(inputBuffer);

                if (minimumIntensityVoltage < 0.0f || minimumIntensityVoltage >= maximumIntensityVoltage) {
                    currentState = ERROR_STATE;
                    return;
                }

                printf("\033[0;32mEnter Scene Angle (0-180):\033[0m\r\n");
                Get_Line_From_Terminal(inputBuffer, 32);
                userSceneTargetAngle = atoi(inputBuffer);

                configurationIsComplete = 1;
                printf("\033[1;32m✔ Setup Complete! Press Blue Button to start.\033[0m");
            }
            break;

        case AUTONOMOUS_STATE: {
            if (lastState != AUTONOMOUS_STATE) {
                printf("\r\n\033[1;45;37m >>> SYSTEM MODE: AUTONOMOUS <<< \033[0m\r\n");
                lastState = AUTONOMOUS_STATE;
            }

            // LED Chase visual
            uint32_t chaseTick = HAL_GetTick();
            CLEAR_ALL_LEDS();
            TURN_ON(1 << (12 + (chaseTick / 250 % 4)));

            HAL_ADC_Start(&LIGHT_SENSOR);
            if (HAL_ADC_PollForConversion(&LIGHT_SENSOR, 10) == HAL_OK) {
                float measuredV = (HAL_ADC_GetValue(&LIGHT_SENSOR) * 3.3f) / 4095.0f;
                float range = maximumIntensityVoltage - minimumIntensityVoltage;
                if (range != 0) currentLightPercentage = ((measuredV - minimumIntensityVoltage) / range) * 100.0f;

                if (currentLightPercentage > 100.0f) currentLightPercentage = 100.0f;
                if (currentLightPercentage < 0.0f) currentLightPercentage = 0.0f;

                currentTargetAngle = (currentLightPercentage / 100.0f) * 180.0f;
                currentActualAngle += (currentTargetAngle - currentActualAngle) * (0.05f / dampingSeconds);

                uint32_t pulse = 50 + (uint32_t)((currentActualAngle / 180.0f) * 200.0f);
                SET_MOTOR_POSITION(pulse);

                static uint32_t lastPrint = 0;
                if (HAL_GetTick() - lastPrint > 500) {
                    printf("\033[0;35m[AUTO] Angle: %.1f | LDR: %.2fV\033[0m\r", currentActualAngle, measuredV);
                    lastPrint = HAL_GetTick();
                }
            }
            HAL_ADC_Stop(&LIGHT_SENSOR);
            break;
        }

        case MANUAL_STATE: {
            if (lastState != MANUAL_STATE) {
                printf("\r\n\033[1;44;37m >>> SYSTEM MODE: MANUAL <<< \033[0m\r\n");
                lastState = MANUAL_STATE;
            }
            CLEAR_ALL_LEDS();
            if ((HAL_GetTick() / 500) % 2 == 0) TURN_ON(BLUE_LED_PIN);

            static uint32_t manualPrintTimer = 0;
            if (HAL_GetTick() - manualPrintTimer > 2000) {
                printf("\033[0;34mNOTICE: manual sistem does not work sorry\033[0m\r\n");
                manualPrintTimer = HAL_GetTick();
            }
            break;
        }

        case SCENE_STATE:
            if (lastState != SCENE_STATE) {
                printf("\r\n\033[1;42;37m >>> SYSTEM MODE: SCENE <<< \033[0m\r\n");
                printf("\033[0;32mMoving to Preset: %d degrees\033[0m\r\n", userSceneTargetAngle);
                lastState = SCENE_STATE;
            }
            CLEAR_ALL_LEDS();
            TURN_ON(GREEN_LED_PIN);

            uint32_t scenePulse = 50 + (uint32_t)((userSceneTargetAngle / 180.0f) * 200.0f);
            SET_MOTOR_POSITION(scenePulse);
            break;

        case ERROR_STATE:
            if (lastState != ERROR_STATE) {
                printf("\r\n\033[1;41;37m ##################################### \033[0m\r\n");
                printf("\033[1;41;37m          FATAL SYSTEM ERROR           \033[0m\r\n");
                printf("\033[1;41;37m ##################################### \033[0m\r\n");
                printf("\033[0;31mInvalid input. Hardware locked for safety.\033[0m\r\n");
                lastState = ERROR_STATE;
            }
            CLEAR_ALL_LEDS();
            if ((HAL_GetTick() / 200) % 2 == 0) TURN_ON(RED_LED_PIN);
            SET_MOTOR_POSITION(50); // Safety return
            break;
    }
}

/**
 * @brief  Initializes GPIO pins for the colours and the blue Button.
 */

void Initialize_Status_LEDs_and_Buttons(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GREEN_LED_PIN | ORANGE_LED_PIN | RED_LED_PIN | BLUE_LED_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = USER_BUTTON_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(BUTTON_PORT, &GPIO_InitStruct);

    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}


/**
 * @brief  Initializes Timer in PWM mode to control the Servo Motor.
 */
void Initialize_Blind_Motor_Timer(void) {
    __HAL_RCC_TIM9_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Alternate = GPIO_AF3_TIM9;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    MOTOR_CONTROLLER.Instance = TIM9;
    MOTOR_CONTROLLER.Init.Prescaler = 1280 - 1;
    MOTOR_CONTROLLER.Init.Period = 2000 - 1;
    HAL_TIM_PWM_Init(&MOTOR_CONTROLLER);

    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 150;
    HAL_TIM_PWM_ConfigChannel(&MOTOR_CONTROLLER, &sConfigOC, MOTOR_CHANNEL);
    HAL_TIM_PWM_Start(&MOTOR_CONTROLLER, MOTOR_CHANNEL);
}
/**
 * @brief  Initializes ADC1 to read analog light levels from the LDR.
 */

void Initialize_Light_Sensing_Hardware(void) {
    __HAL_RCC_ADC1_CLK_ENABLE();
    LIGHT_SENSOR.Instance = ADC1;
    LIGHT_SENSOR.Init.Resolution = ADC_RESOLUTION_12B;
    HAL_ADC_Init(&LIGHT_SENSOR);

    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
    HAL_ADC_ConfigChannel(&LIGHT_SENSOR, &sConfig);
}
/**
 * @brief  Configures the system clocks for maximum performance.
 */
void Configure_System_Clock(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 4;
    RCC_OscInitStruct.PLL.PLLN = 128;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5);
}

/**
 * @brief  Callback for the blue user button to cycle through system modes.
 * @param  GPIO_Pin The pin that triggered the interrupt.
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == USER_BUTTON_PIN && configurationIsComplete && currentState != ERROR_STATE) {
        currentState++;
        if (currentState > SCENE_STATE) currentState = AUTONOMOUS_STATE;
    }
}

void EXTI0_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(USER_BUTTON_PIN);
}
