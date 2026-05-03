![Banner image for Hardware, Microcontrollers and Sensors at University of Staffordshire](/BB_Banner_HMS_ULTRA@300x.png)
#Automated Smart Blind IoT Prototype.
A real-time embedded system designed for office automation that adjusts blinds based on light intensity, manual overrides, and scheduled scenes.

## System Hardware Requirements
Microcontroller: STM32F407VGT6 Discovery Board.  
Peripherals:
LDR (connected to ADC) for light sensing.  
Servo Motor (controlled via PWM) for blind actuation.  
I2C Device for manual override communication (this des not work).  
Serial Terminal (115200 baud) for configuration.

## Installation & Setup
system enters the Initial State on startup to capture user settings (volts, angles, and scene setting) via the terminal.

Blue User Button cycles through:

Autonomous: Automatic light tracking.  

Manual: Remote control via I2C.  

Scene: Time-based position recalls.

LED Indicators: List what each color means (Orange = Setup, Green = Scene, Blue = Manual, Red = Error).

## For the demo date:
-Will need a driver so to get that:
        -go on ioc and generate code
        -see if it builds properly --> if not: click on the Driver forlder
                                                -STM32F4xx_HAL_Driver and right click on src
                                                src  and look for resource config--> exlude from build
                                                -remove both options and save
                                                NOW IT SHOULD BUILD!!!
                                                