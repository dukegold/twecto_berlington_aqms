/****************************************************************************
 *  Copyright 2023 Twecto Solutions PVT LTD                                 *
 *  All Rights Reserved.                                                    *
 *                                                                          *
 * All information contained herein is, and remains the property of         *
 * Twecto Solutions PVT LTD and its suppliers, if any.  The intellectual    *
 * and technical concepts contained herein are proprietary to Twecto        *
 * Solutions PVT LTD and its suppliers.Dissemination of this information or *
 * reproduction of this material is strictly forbidden unless prior written *
 * permission is obtained from Twecto Solutions PVT LTD.                    *
 *                                                                          *
 * Author:                                                                  *
 *  Aftab Usmani                                                            *
 *                                                                          *
 * Date Created:                                                            *
 *  06/24/2023                                                              *
 ***************************************************************************/

#ifndef SYSVARIABLES_H
#define SYSVARIABLES_H
#include "pinmap.h"

// ########################## Product Info #########################################
#define DEVICE_ID "AAQMS5301"
#define DEV_SER "2500000055301"
const uint64_t dev_ser = 2500000055301UL;
#define FIRMNAME "Twecto Solutions"
const char auth_pass[] =  "5432";
#define COMPANY_TITLE "Twecto Solutions\n"
#define FW_VER "1.00"
// ############################# Network Related ###################################
// MQTT broker / IoT Hub settings
#define IOT_SERVER      "iothub.fogwing.net"
#define IOT_PUB_TOPIC   "fwent/edge/XXXXXXXXXXXXXXXX/inbound"
#define MQTT_CLIENT_ID  "XXXX-XXXX-XXXX-XXXX"
#define MQTT_USERNAME   "aaqms5301"
#define MQTT_PASS       "Aq#250000055301"
// Default WiFi credentials (overridden by EEPROM once set via BLE/config)
#define DEF_WIFI_SSID   "Airtel_muaz fibre"
#define DEF_WIFI_PASS   "9045@muaZ"
#define WIFI_RETRY_MS   30000UL   // Reconnect attempt interval (ms)
#define MQTT_PUBLISH_MS 60000UL   // MQTT publish interval (ms)
// NTP Time Sync
#define NTP_SERVER1       "pool.ntp.org"
#define NTP_SERVER2       "time.nist.gov"
#define NTP_GMT_OFFSET_S  19800        // IST = UTC+5:30 (5*3600 + 30*60)
#define NTP_DST_OFFSET_S  0
#define NTP_SYNC_MS       86400000UL   // Re-sync RTC from NTP every 24 hours
// ########################## GUI #########################################
#define LCD_UPDATE_TIME       4000UL // LCD screen refresh period
#define NEXTION_BAUD_RATE     230400 //Nextion Baud rate
#define INTERVAL_LOWER_LIMIT       2 // Lower limit in minutes for off interval input
#define INTERVAL_UPPER_LIMIT      60 // Upper limit in minutes for off interval input

// ##########################Sensors #########################################
#define NUM_SENSORS      7
#define SENSORS_PER_PAGE 4
#define NUM_PAGES        2

const char *sensor_names[] = {
  "CO2",
  "PM2.5",
  "PM10",
  "TVOC",
  "Temp",
  "Humi",
  "AQI"
};
const char *sensor_units[] = {
  "ppm",
  "ug/m3",
  "ug/m3",
  "ppb",
  "C",
  "%rh",
  ""
};
// JSON keys used in MQTT payload — must align with sensor_names order
const char *sensor_mqtt_param[] = {
  "CO2",
  "PM2P5",
  "PM10",
  "TVOC",
  "TEMP",
  "HUMI",
  "AQI"
};
enum sens_idx {
  E_CO2   = 0,
  E_PM2P5 = 1,
  E_PM10  = 2,
  E_TVOC  = 3,
  E_TEMP  = 4,
  E_HUMI  = 5,
  E_AQI   = 6
};
// ####################################### EEPROM Map #######################################
#include "eeprom_map.h"

#define EEPROM_MAGIC_NUM        0x68 //Number to check for during first boot (bump on sensor config change)

// #################################### Modbus #####################################
#define MODBUSS          Serial1 // RX, TX
#define MODBUS_BAUD      9600UL
#define MODBUS_SLAVE_ID  1
#define NUM_MB_REGS      6+(2*NUM_SENSORS)
#define SERIAL_BUFFER_SIZE 256
 
#define MB_SER_ADDR      1
#define MB_SLAVE_ADDR    5
#define MB_SEN0_ADDR     6
#define MB_DT_ADDR       20 // Date/Time: Year(20) Mon(21) Day(22) Hr(23) Min(24) Sec(25)

// ##########################Serial ports and pins #########################################
#define RXD2 16
#define TXD2 17
#define RXD1 32
#define TXD1 33

// ##########################SD File creation #########################################
#define fileHeader "Date, Time, FCL (mg/L)\n"
#define SDCSPIN 5 //ESP32 CS
#endif

