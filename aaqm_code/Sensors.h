/****************************************************************************
 *  Sensors.h — All sensors are RS-485 Modbus RTU                          *
 *                                                                          *
 *  Slave ID 1 : CO2         (1 register  @ CO2_REG_ADDR)                  *
 *  Slave ID 2 : PM2.5+PM10  (2 registers @ PM25_REG_ADDR)                 *
 *  Slave ID 4 : Temp+Humi   (2 registers @ TEMP_REG_ADDR)                 *
 *  Slave ID 3 : TVOC        (1 register  @ TVOC_REG_ADDR)                 *
 *                                                                          *
 *  AQI is computed (US-EPA standard, dominant-pollutant method)            *
 *  using PM2.5 and PM10 sub-indices.                                       *
 ***************************************************************************/
#ifndef SENSORS_H
#define SENSORS_H

#include "Sys_Variables.h"
#include <HardwareSerial.h>
#include <ModbusMaster.h>
#include <SoftwareSerial.h>

#define DEBUG_EN

// ---- Modbus Master serial (RS-485 bus shared by all sensors) ----
#define MB_MASTER_BAUD     9600
#define MB_MASTER_RX_PIN   PIN_SENSOR_RX   // pin 26 (from pinmap.h — SoftwareSerial)
#define MB_MASTER_TX_PIN   PIN_SENSOR_TX   // pin 25 (from pinmap.h — SoftwareSerial)

#define MB_READ_RETRIES    1               // Retry count on Modbus timeout before marking sensor offline

// ---- CO2 sensor  (Slave ID 1) ----
#define CO2_SLAVE_ID       1
#define CO2_REG_ADDR       0x0000   // Holding register — CO2 raw value (÷10 = ppm)
#define CO2_SCALE          1.0f     // Sensor sends raw × 10 (e.g. 4150 = 415.0 ppm)

// ---- PM2.5 + PM10 sensor (Slave ID 2) ----
#define PM_SLAVE_ID        2
#define PM25_REG_ADDR      0x0000   // Holding register — PM2.5 in ug/m3
#define PM10_REG_ADDR      0x0001   // Holding register — PM10  in ug/m3

// ---- Temperature + Humidity sensor (Slave ID 4) ----
#define TEMP_HUMI_SLAVE_ID 4
#define TEMP_REG_ADDR      0x0000   // Holding register — raw value (x TEMP_SCALE = °C)
#define HUMI_REG_ADDR      0x0001   // Holding register — raw value (x HUMI_SCALE = %RH)
#define TEMP_SCALE         0.01f    // Sensor sends value × 100 (e.g. 2534 = 25.34 °C)
#define HUMI_SCALE         0.01f    // Sensor sends value × 100 (e.g. 6120 = 61.20 %RH)

// ---- TVOC sensor (Slave ID 3) ----
#define TVOC_SLAVE_ID      3
#define TVOC_REG_ADDR      0x0000   // Holding register — TVOC value in ppb

class Sensors {
  private:
    float zcal[NUM_SENSORS];
    float ulim[NUM_SENSORS];
    float llim[NUM_SENSORS];

    // One ModbusMaster instance per RS-485 slave
    ModbusMaster             co2_sensor;
    ModbusMaster             pm_sensor;
    ModbusMaster             temp_humi_sensor;
    ModbusMaster             tvoc_sensor;

    // Shared RS-485 software serial
    EspSoftwareSerial::UART  mb_master_serial;

    // External poll callback (called during waits to keep Modbus slave responsive)
    void (*_pollCb)(void);

    // Non-blocking delay that calls the poll callback repeatedly
    void busyWait(unsigned long ms) {
      unsigned long t0 = millis();
      while (millis() - t0 < ms) {
        if (_pollCb) _pollCb();
        delayMicroseconds(200);
      }
    }

    /*------------------------------------------------------------------
     * US-EPA linear interpolation for one pollutant band
     *------------------------------------------------------------------*/
    float calcSubIndex(float Cp,
                       const float *cLo, const float *cHi,
                       const float *iLo, const float *iHi,
                       int bands)
    {
      for (int i = 0; i < bands; i++) {
        if (Cp >= cLo[i] && Cp <= cHi[i]) {
          return ((iHi[i] - iLo[i]) / (cHi[i] - cLo[i])) *
                 (Cp - cLo[i]) + iLo[i];
        }
      }
      return 500.0f; // beyond highest breakpoint → Hazardous
    }

    /*------------------------------------------------------------------
     * Compute AQI (US-EPA dominant-pollutant method)
     *   Returns max( AQI_PM2.5 , AQI_PM10 )
     *------------------------------------------------------------------*/
    float calcAQI(float pm25, float pm10)
    {
      // PM2.5 breakpoints (24-hr ug/m3) → AQI index
      static const float p25_clo[] = { 0.0f, 12.1f,  35.5f,  55.5f, 150.5f, 250.5f, 350.5f };
      static const float p25_chi[] = {12.0f, 35.4f,  55.4f, 150.4f, 250.4f, 350.4f, 500.4f };
      static const float p25_ilo[] = {  0,    51,    101,    151,    201,    301,    401 };
      static const float p25_ihi[] = { 50,   100,    150,    200,    300,    400,    500 };

      // PM10 breakpoints (24-hr ug/m3) → AQI index
      static const float p10_clo[] = {  0,   55,  155,  255,  355,  425,  505 };
      static const float p10_chi[] = { 54,  154,  254,  354,  424,  504,  604 };
      static const float p10_ilo[] = {  0,   51,  101,  151,  201,  301,  401 };
      static const float p10_ihi[] = { 50,  100,  150,  200,  300,  400,  500 };

      float aqi_p25 = calcSubIndex(pm25, p25_clo, p25_chi, p25_ilo, p25_ihi, 7);
      float aqi_p10 = calcSubIndex(pm10, p10_clo, p10_chi, p10_ilo, p10_ihi, 7);
      return (aqi_p25 > aqi_p10) ? aqi_p25 : aqi_p10;
    }

  public:

    void begin(void)
    {
      _pollCb = NULL;
      // Shared RS-485 UART for all Modbus slaves
      mb_master_serial.begin(MB_MASTER_BAUD,
                             EspSoftwareSerial::SWSERIAL_8N1,
                             MB_MASTER_RX_PIN,
                             MB_MASTER_TX_PIN,
                             false);
      co2_sensor.begin      (CO2_SLAVE_ID,       mb_master_serial);
      pm_sensor.begin       (PM_SLAVE_ID,         mb_master_serial);
      temp_humi_sensor.begin(TEMP_HUMI_SLAVE_ID,  mb_master_serial);
      tvoc_sensor.begin     (TVOC_SLAVE_ID,        mb_master_serial);

    #ifdef DEBUG_EN
      Serial.println("All RS-485 Modbus sensors initialized.");
    #endif
    }

      void setPollCallback(void (*cb)(void)) { _pollCb = cb; }

      void set_params(float *zcals, float *ulims, float *llims){
      for(int i = 0; i < NUM_SENSORS; i++){
        zcal[i] = zcals[i];
        ulim[i] = ulims[i];
        llim[i] = llims[i];
      }
    }

    void sensor_update(float *sensor_values, bool *sensor_con)
    {
      int      result;
      uint16_t data;

      // Flush any stale bytes before starting a new read cycle
      while (mb_master_serial.available()) mb_master_serial.read();

      // ---- CO2 (Slave 1) ---- //
      for (int _retry = 0; _retry <= MB_READ_RETRIES; _retry++) {
        result = co2_sensor.readHoldingRegisters(CO2_REG_ADDR, 1);
        if (result == co2_sensor.ku8MBSuccess) break;
        while (mb_master_serial.available()) mb_master_serial.read(); // flush stale response
        busyWait(50);
      }
      if (result == co2_sensor.ku8MBSuccess) {
        data = co2_sensor.getResponseBuffer(0);
        sensor_values[E_CO2] = (float)data * CO2_SCALE - zcal[E_CO2];
        sensor_con[E_CO2] = true;
      } else {
        sensor_con[E_CO2] = false;
        while (mb_master_serial.available()) mb_master_serial.read();
      }
      busyWait(20);
    #ifdef DEBUG_EN
      Serial.printf("CO2 read %s (result=0x%02X).\n", sensor_con[E_CO2] ? "OK" : "FAIL", result);
    #endif

      // ---- PM2.5 + PM10 (Slave 2, 2 sequential registers) ---- //
      for (int _retry = 0; _retry <= MB_READ_RETRIES; _retry++) {
        result = pm_sensor.readHoldingRegisters(PM25_REG_ADDR, 2);
        if (result == pm_sensor.ku8MBSuccess) break;
        while (mb_master_serial.available()) mb_master_serial.read();
        busyWait(50);
      }
      if (result == pm_sensor.ku8MBSuccess) {
        sensor_values[E_PM2P5] = (float)pm_sensor.getResponseBuffer(0) - zcal[E_PM2P5];
        sensor_values[E_PM10]  = (float)pm_sensor.getResponseBuffer(1) - zcal[E_PM10];
        sensor_con[E_PM2P5] = true;
        sensor_con[E_PM10]  = true;
      } else {
        sensor_con[E_PM2P5] = false;
        sensor_con[E_PM10]  = false;
        while (mb_master_serial.available()) mb_master_serial.read();
      }
      busyWait(20);
    #ifdef DEBUG_EN
      Serial.printf("PM read %s (result=0x%02X).\n", sensor_con[E_PM2P5] ? "OK" : "FAIL", result);
    #endif

      // ---- Temperature + Humidity (Slave 4, 2 sequential registers) ---- //
      for (int _retry = 0; _retry <= MB_READ_RETRIES; _retry++) {
        result = temp_humi_sensor.readHoldingRegisters(TEMP_REG_ADDR, 2);
        if (result == temp_humi_sensor.ku8MBSuccess) break;
        while (mb_master_serial.available()) mb_master_serial.read();
        busyWait(50);
      }
      if (result == temp_humi_sensor.ku8MBSuccess) {
        sensor_values[E_TEMP] = (float)temp_humi_sensor.getResponseBuffer(0) * TEMP_SCALE - zcal[E_TEMP];
        sensor_values[E_HUMI] = (float)temp_humi_sensor.getResponseBuffer(1) * HUMI_SCALE - zcal[E_HUMI];
        sensor_con[E_TEMP] = true;
        sensor_con[E_HUMI] = true;
      } else {
        sensor_con[E_TEMP] = false;
        sensor_con[E_HUMI] = false;
        while (mb_master_serial.available()) mb_master_serial.read();
      }
      busyWait(20);
    #ifdef DEBUG_EN
      Serial.printf("Temp/Humi read %s (result=0x%02X).\n", sensor_con[E_TEMP] ? "OK" : "FAIL", result);
    #endif

      // ---- TVOC (Slave 3) ---- //
      for (int _retry = 0; _retry <= MB_READ_RETRIES; _retry++) {
        result = tvoc_sensor.readHoldingRegisters(TVOC_REG_ADDR, 1);
        if (result == tvoc_sensor.ku8MBSuccess) break;
        while (mb_master_serial.available()) mb_master_serial.read();
        busyWait(50);
      }
      if (result == tvoc_sensor.ku8MBSuccess) {
        data = tvoc_sensor.getResponseBuffer(0);
        sensor_values[E_TVOC] = (float)data - zcal[E_TVOC];
        sensor_con[E_TVOC] = true;
      } else {
        sensor_con[E_TVOC] = false;
        while (mb_master_serial.available()) mb_master_serial.read();
      }
      busyWait(20);
    #ifdef DEBUG_EN
      Serial.printf("TVOC read %s (result=0x%02X).\n", sensor_con[E_TVOC] ? "OK" : "FAIL", result);
    #endif

      // ---- AQI (computed — US-EPA dominant-pollutant method) ---- //
      if (sensor_con[E_PM2P5] || sensor_con[E_PM10]) {
        float pm25 = sensor_con[E_PM2P5] ? sensor_values[E_PM2P5] : 0.0f;
        float pm10 = sensor_con[E_PM10]  ? sensor_values[E_PM10]  : 0.0f;
        sensor_values[E_AQI] = calcAQI(pm25, pm10);
        sensor_con[E_AQI] = true;
      } else {
        sensor_con[E_AQI] = false;
      }
    #ifdef DEBUG_EN
      Serial.println("AQI computed.");
    #endif

      // ---- Clamp all live readings to configured limits ---- //
      for (int x = 0; x < NUM_SENSORS; x++) {
        if (sensor_con[x]) {
          if (sensor_values[x] > ulim[x]) sensor_values[x] = ulim[x];
          if (sensor_values[x] < llim[x]) sensor_values[x] = llim[x];
        } else {
          sensor_values[x] = -1;
        }
      }
    }
};
#endif
