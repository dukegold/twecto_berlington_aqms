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

#define DEBUG_EN //Uncomment to print Serial debug
#include <I2C_eeprom.h>
#include <Wire.h>
#include <HardwareSerial.h>
#include <RTClib.h>
#include "Sys_Variables.h"
#include <Nextion.h>
#include "nextion_objects.h"
#include "Sensors.h"
#include <ModbusSlave.h> //https://github.com/yaacov/ArduinoModbusSlave
#include <WiFi.h>
#include <PubSubClient.h>
/********Function Prototypes ****************/
uint8_t readMemory(uint8_t fc, uint16_t address, uint16_t length);
uint8_t writeMemory(uint8_t fc, uint16_t address, uint16_t length);

/******* Code objects **********/
I2C_eeprom eeprom(0x50, I2C_DEVICESIZE_24LC32);
// Modbus Out
Modbus mb_slave(MODBUSS, MODBUS_SLAVE_ID,MODBUS_CONTROL_PIN_NONE);
Sensors sensors;
RTC_DS1307 rtc;
bool rtcFound = false;
// MQTT / WiFi objects
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Build a JSON payload from sensor readings and publish to MQTT broker.
void sensor_mqtt(float *sensor_val, bool *sensor_con) {
  String payload = "{";
  for (int j = 0; j < NUM_SENSORS; j++) {
    payload += "\"";
    payload += sensor_mqtt_param[j];
    payload += "\": ";
    if (sensor_con[j])
      payload += sensor_val[j];
    else
      payload += "-99999";
    if (j != (NUM_SENSORS - 1))
      payload += ",";
  }
  payload += "}";
  mqttClient.publish(IOT_PUB_TOPIC, payload.c_str());
}
/******* Code Variables for EEPROM**********/
uint8_t   control_interval;
float     sensor_zero_off[NUM_SENSORS];
float     sensor_upper_lim[NUM_SENSORS];
float     sensor_lower_lim[NUM_SENSORS];
float     sensor_thresh[NUM_SENSORS];
uint8_t   mb_slave_id;
/******* Code Variables for Logic**********/
uint8_t sensor_page_num=0;
uint8_t config_page_num=0;
uint8_t control_mode = 1; // 1: Automatic, 2: Manual, 4:Off
float sensor_val[NUM_SENSORS]; // Sensor value
bool sensor_con[NUM_SENSORS];
bool sensor_over_thresh[NUM_SENSORS];
bool loop_exit_update = false, log_choice_update = false, force_lcd_update;
long int lastTime, lcdTime, menuTime;
String buf;
char str_rep[75];
char      wifi_ssid[40];
char      wifi_password[40];
bool      wifi_con   = false;
long int  wifiTime   = 0;
long int  mqttTime   = 0;
long int  ntpSyncTime = -(long int)NTP_SYNC_MS; // Force NTP sync on first WiFi connect
long int  rtcPrintTime = 0;  // For periodic RTC serial print
uint32_t current_page = LOGO_PAGE;
uint16_t modbus_regs[NUM_MB_REGS+10]; // +10 covers 6 datetime regs (20-25) + safety
uint32_t motor_time = 0;
bool      sensor_thresh_viol;
bool update_sensor_params = false;
#include "nextion_callbacks.h"

// Sync RTC with NTP time (IST). Call only when WiFi is connected.
void syncRtcFromNtp() {
  configTime(NTP_GMT_OFFSET_S, NTP_DST_OFFSET_S, NTP_SERVER1, NTP_SERVER2);
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 1500)) {
    if (rtcFound)
      rtc.adjust(DateTime(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1,
                          timeinfo.tm_mday, timeinfo.tm_hour,
                          timeinfo.tm_min, timeinfo.tm_sec));
    #ifdef DEBUG_EN
    Serial.printf("NTP synced: %02d/%02d/%04d %02d:%02d:%02d (IST)\n",
      timeinfo.tm_mday, timeinfo.tm_mon + 1, timeinfo.tm_year + 1900,
      timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    if (rtcFound) {
      DateTime now = rtc.now();
      Serial.printf("RTC now reads: %02d/%02d/%04d %02d:%02d:%02d\n",
        now.day(), now.month(), now.year(), now.hour(), now.minute(), now.second());
    }
    #endif
  } else {
    #ifdef DEBUG_EN
    Serial.println("NTP sync failed — check internet connection.");
    #endif
  }
}

void setup() {
  /*************************** Initialize IOs **************************/
  //pinMode(PIN_MOTOR, OUTPUT);
  //digitalWrite(PIN_MOTOR,  HIGH); //Active Low Relay
  /*********************** Initialize Serial ports *********************/


 Wire.begin();
 eeprom.begin();

  Serial.begin(115200);     //Debug

  // ---- Nextion HMI Init ----
  // Nextion stores baud rate in its own flash. Boot it at default 9600,
  // send baud-change command, then re-init ESP32 Serial2 at the new rate.
  // NOTE: Nextion REBOOTS when it receives the baud command — its intro page
  // 5-second timer restarts. We must wait long enough for it to fully reboot
  // AND for the intro timer to expire before sending the page command.
  Serial2.begin(9600, SERIAL_8N1, PIN_HMI_RX, PIN_HMI_TX);
  delay(2000);                          // Wait for Nextion to fully boot at 9600
  nexInit();
  sprintf(str_rep,"baud=%d",NEXTION_BAUD_RATE);
  sendCommand(str_rep);                 // Nextion reboots here at 230400
  // Do NOT call recvRetCommandFinished() here — response comes at 230400,
  // we are still at 9600 so we cannot read it. Discard silently.
  while(Serial2.available()) Serial2.read();
  Serial2.begin(NEXTION_BAUD_RATE, SERIAL_8N1, PIN_HMI_RX, PIN_HMI_TX);
  delay(6000);                          // Wait for Nextion reboot + 5-sec intro timer to expire (must be >5s)
  while(Serial2.available()) Serial2.read();
  nexInit();
  //Wire.begin();
  /******************* Intialize EEPROM ******************/
   //eeprom.begin();

  if(eeprom.readByte(EEP_MAGIC_NUM) != EEPROM_MAGIC_NUM){
    //Defaults
    control_interval        = 1     ; // Motor control interval in minutes.
    // ---- Zero calibration offsets ----
    sensor_zero_off[E_CO2]   = 0.0  ; // CO2    ppm
    sensor_zero_off[E_PM2P5] = 0.0  ; // PM2.5  ug/m3
    sensor_zero_off[E_PM10]  = 0.0  ; // PM10   ug/m3
    sensor_zero_off[E_TVOC]  = 0.0  ; // TVOC   ppb
    sensor_zero_off[E_TEMP]  = 0.0  ; // Temp   °C
    sensor_zero_off[E_HUMI]  = 0.0  ; // Humi   %rh
    sensor_zero_off[E_AQI]   = 0.0  ; // AQI    (computed — offset not applied)
    // ---- Upper limits ----
    sensor_upper_lim[E_CO2]   = 5000 ; // CO2    ppm
    sensor_upper_lim[E_PM2P5] = 500  ; // PM2.5  ug/m3
    sensor_upper_lim[E_PM10]  = 600  ; // PM10   ug/m3
    sensor_upper_lim[E_TVOC]  = 1000 ; // TVOC   ppb
    sensor_upper_lim[E_TEMP]  = 60   ; // Temp   °C
    sensor_upper_lim[E_HUMI]  = 100  ; // Humi   %rh
    sensor_upper_lim[E_AQI]   = 500  ; // AQI    (US-EPA max)
    // ---- Lower limits ----
    sensor_lower_lim[E_CO2]   = 0    ; // CO2    ppm
    sensor_lower_lim[E_PM2P5] = 0    ; // PM2.5  ug/m3
    sensor_lower_lim[E_PM10]  = 0    ; // PM10   ug/m3
    sensor_lower_lim[E_TVOC]  = 0    ; // TVOC   ppb
    sensor_lower_lim[E_TEMP]  = -10  ; // Temp   °C
    sensor_lower_lim[E_HUMI]  = 0    ; // Humi   %rh
    sensor_lower_lim[E_AQI]   = 0    ; // AQI
    // ---- Alert thresholds ----
    sensor_thresh[E_CO2]   = 1000  ; // CO2    ppm  (ASHRAE comfort limit)
    sensor_thresh[E_PM2P5] = 35.4  ; // PM2.5  ug/m3 (US-EPA Good/Moderate boundary)
    sensor_thresh[E_PM10]  = 54    ; // PM10   ug/m3 (US-EPA Good/Moderate boundary)
    sensor_thresh[E_TVOC]  = 500   ; // TVOC   ppb
    sensor_thresh[E_TEMP]  = 45    ; // Temp   °C
    sensor_thresh[E_HUMI]  = 80    ; // Humi   %rh
    sensor_thresh[E_AQI]   = 100   ; // AQI    >100 = Unhealthy for sensitive groups
    mb_slave_id               = 1  ; // Modbus output slave ID.
    //EEPROM Default Updates
    eeprom.writeByte(EEP_CONTROL_INTERVAL,control_interval);
    eeprom.writeByte(EEP_MAGIC_NUM,EEPROM_MAGIC_NUM);
    for(int x=0;x<NUM_SENSORS;x++){
      eeprom.writeBlock(EEP_SN0_ZERO_CAL_OFF+4*x,(uint8_t*) &sensor_zero_off[x],4);
      eeprom.writeBlock(EEP_SN0_UPPER_LIMIT+4*x,(uint8_t*) &sensor_upper_lim[x],4);
      eeprom.writeBlock(EEP_SN0_LOWER_LIMIT+4*x,(uint8_t*) &sensor_lower_lim[x],4);
      eeprom.writeBlock(EEP_SN0_THRESHOLD+4*x,(uint8_t*) &sensor_thresh[x],4);
    }
    eeprom.writeByte(EEP_SLAVE_ID,mb_slave_id);
    sprintf(wifi_ssid, DEF_WIFI_SSID);
    sprintf(wifi_password, DEF_WIFI_PASS);
    eeprom.writeBlock(EEP_WIFI_SSID, (uint8_t*)wifi_ssid, 40);
    eeprom.writeBlock(EEP_WIFI_PASS, (uint8_t*)wifi_password, 40);

    //Nextion EEPROM Write
    for(int x=0;x<NUM_SENSORS;x++){
      sprintf(str_rep,"wepo \"%s\",%d",sensor_names[x],6*x);
      sendCommand(str_rep);
      recvRetCommandFinished();
      sprintf(str_rep,"wepo \"%s\",%d",sensor_units[x],24+6*x);
      sendCommand(str_rep);
      recvRetCommandFinished();
    }
  }
  else{
    //Load from EEPROM
    control_interval = eeprom.readByte(EEP_CONTROL_INTERVAL);
    for(int x=0;x<NUM_SENSORS;x++){
      eeprom.readBlock(EEP_SN0_ZERO_CAL_OFF+(4*x),(uint8_t*) &sensor_zero_off[x],4);
      eeprom.readBlock(EEP_SN0_UPPER_LIMIT+4*x,(uint8_t*) &sensor_upper_lim[x],4);
      eeprom.readBlock(EEP_SN0_LOWER_LIMIT+4*x,(uint8_t*) &sensor_lower_lim[x],4);
      eeprom.readBlock(EEP_SN0_THRESHOLD+4*x,(uint8_t*) &sensor_thresh[x],4);
    }
    mb_slave_id = eeprom.readByte(EEP_SLAVE_ID);
    eeprom.readBlock(EEP_WIFI_SSID, (uint8_t*)wifi_ssid, 40);
    eeprom.readBlock(EEP_WIFI_PASS, (uint8_t*)wifi_password, 40);
    // Fall back to defaults if EEPROM slot was never written
    if (wifi_ssid[0] == (char)0xFF || wifi_ssid[0] == '\0') {
      sprintf(wifi_ssid, DEF_WIFI_SSID);
      sprintf(wifi_password, DEF_WIFI_PASS);
      eeprom.writeBlock(EEP_WIFI_SSID, (uint8_t*)wifi_ssid, 40);
      eeprom.writeBlock(EEP_WIFI_PASS, (uint8_t*)wifi_password, 40);
    }
  } 
  /****************** Nextion Globals  ***********************/

  //Nextion Function attachments to buttons 
  b_config_home.attachPop( b_menu_home_release,    &b_config_home   );
  b_config_save.attachPop( b_config_save_release,  &b_config_save   );
  b_config_next.attachPop( b_config_next_release,  &b_config_next   );
  b_cycle_home.attachPop(  b_menu_home_release,    &b_cycle_home   );
  b_cycle_save.attachPop(  b_cycle_save_release,   &b_cycle_save   );
  b_ctrl_home.attachPop(   b_menu_home_release,    &b_ctrl_home   );
  b_ctrl_save.attachPop(   b_ctrl_save_release,    &b_ctrl_save   );
  b_home_menu.attachPop(   b_home_menu_release,    &b_home_menu   );
  b_menu_home.attachPop(   b_menu_home_release,    &b_menu_home   );
  b_menu_minfo.attachPop(  b_menu_minfo_release,   &b_menu_minfo   );
  b_menu_config.attachPop( b_menu_config_release,  &b_menu_config   );
  b_menu_cycle.attachPop(  b_menu_cycle_release,   &b_menu_cycle   );
  b_menu_ctrl.attachPop(   b_menu_ctrl_release,    &b_menu_ctrl   );
  b_minfo_home.attachPop(  b_menu_home_release,    &b_minfo_home   );
  b_pass_enter.attachPop(  b_pass_enter_release,   &b_pass_enter   );
  //############ RTC Initialization ###########
  if (!rtc.begin()) {
  #ifdef DEBUG_EN
    Serial.println("RTC not found — date/time registers will read 0.");
  #endif
    rtcFound = false;
  } else {
    rtcFound = true;
    // Only set the time if the oscillator is not running (new module or dead/replaced battery).
    // This preserves the saved time across normal reboots.
    if (!rtc.isrunning()) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      #ifdef DEBUG_EN
      Serial.println("RTC oscillator was stopped — set to compile time: " __DATE__ " " __TIME__);
      #endif
    }
  #ifdef DEBUG_EN
    Serial.println("RTC found.");
  #endif
  }
  //############ Sensors Initialization ###########
  sensors.begin();
  #ifdef DEBUG_EN
  Serial.println("Sensor setup finished.");
  #endif
  // Register poll callback so Modbus slave stays responsive during sensor reads
  sensors.setPollCallback([]{ mb_slave.poll(); });
  sensors.set_params(sensor_zero_off, sensor_upper_lim, sensor_lower_lim);

  /********* Configure the holdingRegister(s). *******/
  mb_slave.cbVector[CB_READ_HOLDING_REGISTERS] = (ModbusCallback) readMemory;
  mb_slave.cbVector[CB_WRITE_HOLDING_REGISTERS] = (ModbusCallback) writeMemory;
  /********* Setup the Device Serial Number in Modbus HR *******/
  modbus_regs[MB_SER_ADDR  ] = dev_ser & 0xffff;
  modbus_regs[MB_SER_ADDR+1] = (dev_ser>>16) & 0xffff;
  modbus_regs[MB_SER_ADDR+2] = (dev_ser>>32) & 0xffff;
  modbus_regs[MB_SER_ADDR+3] = (dev_ser>>48) & 0xffff;
  modbus_regs[MB_SLAVE_ADDR] = mb_slave_id;

  /********* Setup the ModbusRTUSlave *******/
#ifdef DEBUG_EN
  Serial.print("Slave ID:");
  Serial.println(modbus_regs[MB_SLAVE_ADDR]);
#endif
  mb_slave.setUnitAddress(modbus_regs[MB_SLAVE_ADDR]);
  MODBUSS.setRxBufferSize(SERIAL_BUFFER_SIZE);
  MODBUSS.setTxBufferSize(SERIAL_BUFFER_SIZE);
  MODBUSS.begin(MODBUS_BAUD, SERIAL_8N1, RXD1, TXD1);
  mb_slave.begin(MODBUS_BAUD);
  
  /*********************** Nextion Logo Skip check *********************/
  force_lcd_update = true;
  
  lcdTime = millis();

  /*********************** Initialize WiFi ****************************/
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifi_ssid, wifi_password);
  #ifdef DEBUG_EN
  Serial.print("Connecting WiFi...");
  #endif
  for (int i = 0; i < 20; i++) {
    if (WiFi.status() == WL_CONNECTED) break;
    delay(250);
    #ifdef DEBUG_EN
    Serial.print('.');
    #endif
  }
  wifi_con = (WiFi.status() == WL_CONNECTED);
  #ifdef DEBUG_EN
  if (wifi_con) {
    Serial.println("\nWiFi connected.");
    Serial.print("IP Address: "); Serial.println(WiFi.localIP());
    Serial.print("Signal (RSSI): "); Serial.print(WiFi.RSSI()); Serial.println(" dBm");
  } else {
    Serial.println("\nWiFi NOT connected.");
  }
  #endif
  // Sync RTC from NTP on first connect
  if (wifi_con) {
    syncRtcFromNtp();
    ntpSyncTime = millis();
  }
  /*********************** End Initialize WiFi ****************************/

  /*********************** Initialize MQTT Broker **********************/
  mqttClient.setServer(IOT_SERVER, 1883);
  if (wifi_con) {
    bool mqttOk = mqttClient.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASS);
    #ifdef DEBUG_EN
    if (mqttOk) Serial.println("MQTT connected.");
    else        { Serial.print("MQTT connect failed, state: "); Serial.println(mqttClient.state()); }
    #endif
  }
  /*********************** End Initialize MQTT Broker **********************/

  /*********************** Goto Home Page *********************/
  // Flush any stale bytes then send page command and block until Nextion confirms.
  while(Serial2.available()) Serial2.read();
  current_page = HOME_PAGE;
  sprintf(strbuf,"page %d",HOME_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
  #ifdef DEBUG_EN
  Serial.println("Setup finished.");
  #endif

}

void loop(){
  //*******************************
  //***** Nextion Callbacks *******
  //*******************************
  nexLoop(nex_listen_list);
  //*******************************
  //** Modbus Slave transactions **
  //*******************************
  mb_slave.poll();
  //*******************************
  //** Config page retry logic ****
  //*******************************
  if(configNavPending){
    if((millis() - configNavStartMs) < CONFIG_NAV_TIMEOUT_MS){
      if((millis() - configNavLastRetry) >= CONFIG_NAV_RETRY_MS){
        configNavLastRetry = millis();
        while(Serial2.available()) Serial2.read();
        sprintf(strbuf,"page %d",CONFIG_PAGE);
        sendCommand(strbuf);
        delay(100);
        while(Serial2.available()) Serial2.read();
      }
    } else {
      configNavPending = false;
    }
  }
  //**** Update date/time Modbus registers from RTC ****
  if(rtcFound){
    DateTime now = rtc.now();
    modbus_regs[MB_DT_ADDR]   = now.year();
    modbus_regs[MB_DT_ADDR+1] = now.month();
    modbus_regs[MB_DT_ADDR+2] = now.day();
    modbus_regs[MB_DT_ADDR+3] = now.hour();
    modbus_regs[MB_DT_ADDR+4] = now.minute();
    modbus_regs[MB_DT_ADDR+5] = now.second();
    #ifdef DEBUG_EN
    // Print RTC time every 10 seconds so you can compare with what the master receives
    if ((millis() - rtcPrintTime) >= 10000UL) {
      rtcPrintTime = millis();
      Serial.printf("[RTC] %02d/%02d/%04d %02d:%02d:%02d  MB regs[%d-%d]: %d %d %d %d %d %d\n",
        now.day(), now.month(), now.year(), now.hour(), now.minute(), now.second(),
        MB_DT_ADDR, MB_DT_ADDR+5,
        modbus_regs[MB_DT_ADDR], modbus_regs[MB_DT_ADDR+1], modbus_regs[MB_DT_ADDR+2],
        modbus_regs[MB_DT_ADDR+3], modbus_regs[MB_DT_ADDR+4], modbus_regs[MB_DT_ADDR+5]);
    }
    #endif
  }
  if(update_sensor_params){
    sensors.set_params(sensor_zero_off, sensor_upper_lim, sensor_lower_lim);
    update_sensor_params = false;
  }
  //*******************************
  //**** LCD interaction code *****
  //*******************************
  if((millis() - lcdTime > LCD_UPDATE_TIME) || force_lcd_update){
   //Sensor read
    if(sensor_page_num == 0){
      sensors.sensor_update(sensor_val,sensor_con);
      mb_slave.poll(); // Keep slave responsive after sensor read cycle
      #ifdef DEBUG_EN
      Serial.println("Sensor read finished.");
      #endif
      //Update Modbus slave registers
      char *addr;
      for(int x = 0;x<NUM_SENSORS;x++) {
        addr = (char*)  &sensor_val[x];
        modbus_regs[MB_SEN0_ADDR+(x<<1)]    = *(addr);
        modbus_regs[MB_SEN0_ADDR+(x<<1)]   |= *(addr+1)<<8;
        modbus_regs[MB_SEN0_ADDR+(x<<1)+1]  = *(addr+2);
        modbus_regs[MB_SEN0_ADDR+(x<<1)+1] |= *(addr+3)<<8;      
      }
    }
    lcdTime = millis();
    if(current_page == HOME_PAGE){
      if(force_lcd_update){
        sprintf(strbuf,"page %d",HOME_PAGE);
        sendCommand(strbuf);
        delay(150);
        while(Serial2.available()) Serial2.read();
      }
      //Sensor Name,Value,threshold update
      for(int x = 0;x<SENSORS_PER_PAGE;x++){
        int sen_num = sensor_page_num * SENSORS_PER_PAGE + x;
        if(sen_num < NUM_SENSORS) {
          // Names
          t_home_sen_name[x].setText(sensor_names[sen_num]);
          // Units
          t_home_sen_unit[x].setText(sensor_units[sen_num]);
          // Values
          if(sensor_con[sen_num]){
            if(sen_num == E_TEMP)
              sprintf(str_rep,"%.1f",sensor_val[sen_num]);
            else
              sprintf(str_rep,"%.0f",sensor_val[sen_num]);
            t_home_sen_val[x].setText(str_rep);
          }
          else t_home_sen_val[x].setText("NC");
          // Threshold
          sensor_thresh_viol = sensor_val[sen_num] > sensor_thresh[sen_num];
          if(sensor_thresh_viol)
            p_sen_thr[x].setPic(RED_PIC);
          else
            p_sen_thr[x].setPic(GREEN_PIC);
        }
      }
      // Date/time display
      if (rtcFound) {
        DateTime now = rtc.now();
        char dtbuf[20];
        sprintf(dtbuf, "%02d/%02d/%02d %02d:%02d", now.day(), now.month(), now.year() % 100, now.hour(), now.minute());
        t_home_datetime.setText(dtbuf);
      }
      #ifdef DEBUG_EN
      Serial.println("Sensor page updated.");
      #endif
      sensor_page_num++;
      if(sensor_page_num >= NUM_PAGES) sensor_page_num = 0;
      force_lcd_update = false;
    }
  }
  // // FSM
  // //Manual mode control: ON
  // if(control_mode == 2){
  //   digitalWrite(PIN_MOTOR,LOW);
  // }
  // //Manual mode control: OFF
  // else if(control_mode == 4){
  //   digitalWrite(PIN_MOTOR,HIGH);
  // }
  // //Automatic Mode control
  // else{
  //   if(millis() < motor_time + (105000UL)){ // 1:45 minutes
  //     digitalWrite(PIN_MOTOR,LOW);
  //   }
  //   else if( millis() < motor_time + (control_interval * 60000UL)){
  //     digitalWrite(PIN_MOTOR,HIGH);
  //   }
  //   else{
  //     motor_time = millis();
  //   }
  // }

  /*************************************************************
   *  Retry WiFi connection periodically
   *************************************************************/
  if ((uint32_t)(millis() - wifiTime) > WIFI_RETRY_MS) {
    wifiTime = millis();
    wifi_con = (WiFi.status() == WL_CONNECTED);
    if (!wifi_con) {
      WiFi.reconnect();
      // Non-blocking: check on next pass instead of delay
      wifi_con = (WiFi.status() == WL_CONNECTED);
    }
  }
  /*************************************************************
   *  Daily NTP re-sync
   *************************************************************/
  if (wifi_con && (uint32_t)(millis() - ntpSyncTime) >= NTP_SYNC_MS) {
    syncRtcFromNtp();
    ntpSyncTime = millis();
  }
  /*************************************************************
   *  Reconnect to MQTT broker if WiFi is up but MQTT dropped
   *************************************************************/
  if (wifi_con && !mqttClient.connected()) {
    mqttClient.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASS);
  }
  /*************************************************************
   *  Publish sensor data via MQTT at configured interval
   *************************************************************/
  if (wifi_con && mqttClient.connected() &&
      (uint32_t)(millis() - mqttTime) >= MQTT_PUBLISH_MS) {
    mqttTime = millis();
    sensor_mqtt(sensor_val, sensor_con);
    #ifdef DEBUG_EN
    Serial.println("MQTT published.");
    #endif
  }
  /*************************************************************
   *  MQTT keepalive / incoming-message processing
   *************************************************************/
  if (wifi_con && mqttClient.connected()) {
    mqttClient.loop();
  }
}

// Handle the function code Read Holding Registers (FC=03) and write back the values (holding registers).
uint8_t readMemory(uint8_t fc, uint16_t address, uint16_t length)
{
#ifdef DEBUG_EN
  Serial.println("Modbus Read entered");
#endif
  if(address+length <= (NUM_MB_REGS+8)){ // covers sensor regs + 6 datetime regs (to reg 25)
    // Read the requested EEPROM registers.
    for (int i = 0; i < length; i++)
      {
        // Write the value from EEPROM to the response buffer.
        mb_slave.writeRegisterToBuffer(i,  modbus_regs[i+address]);
      }
    return STATUS_OK;
  }
  else
    return STATUS_ILLEGAL_DATA_ADDRESS; 
}

uint8_t writeMemory(uint8_t fc, uint16_t address, uint16_t length)
{
  if((address == MB_SLAVE_ADDR)){
    modbus_regs[MB_SLAVE_ADDR] =  mb_slave.readRegisterFromBuffer(0);
    mb_slave_id = modbus_regs[MB_SLAVE_ADDR];
    eeprom.writeByte(EEP_SLAVE_ID,modbus_regs[MB_SLAVE_ADDR]);
    mb_slave.setUnitAddress(modbus_regs[MB_SLAVE_ADDR]);
    mb_slave.begin(MODBUS_BAUD);
    return STATUS_OK;
  }
  else
    return STATUS_ILLEGAL_DATA_ADDRESS;
    
}
