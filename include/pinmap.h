/**
 * @file pinmap.h
 *
 * The header file includes all the pin definitions used on the ESP32.
 * 
 * @author  Aftab Usmani (email:<usmani12345@gmail.com>)
 * @date    2022/14/3
 * @copyright 
 * Copyright (C) 2019-2022 Twecto Solutions PVT. Ltd. \n
 */
#ifndef PINMAP_H
#define PINMAP_H
/*************************************************
 * GPIOs
 *************************************************/
#define PIN_MOTOR           4

/*************************************************
 * UART Pin Defs
 * Serial2: Used for Nextion HMI interface. Set in NexConfig.h library file
 * Serial1: Used for CL sensor RS-485.
 * Serial: Used for serial debug.
 *************************************************/
#define PIN_HMI_TX   17
#define PIN_HMI_RX   16
#define PIN_PC_TX    1
#define PIN_PC_RX    3
// Modbus Slave output (Serial1 hardware UART — feeds RTU)
#define PIN_MBS_TX   33
#define PIN_MBS_RX   32
// RS-485 Sensor bus SoftwareSerial (Modbus master — reads sensors)
#define PIN_SENSOR_TX  25
#define PIN_SENSOR_RX  26
#endif // PINMAP_H
