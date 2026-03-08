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
#ifndef NEXTION_CALLBACKS_H
#define NEXTION_CALLBACKS_H
#include "Nextion.h"
#include "Sys_Variables.h"
#include "nextion_objects.h"
char strbuf[20];
uint32_t tmpu32;

// Flag: when true, main loop keeps retrying page navigation to CONFIG_PAGE
bool configNavPending = false;
unsigned long configNavStartMs = 0;
unsigned long configNavLastRetry = 0;
#define CONFIG_NAV_TIMEOUT_MS 3000  // give up after 3 seconds
#define CONFIG_NAV_RETRY_MS   500   // retry interval

/*******************************************************
 ******************** Home Page callbacks **************
 *******************************************************/
void b_home_menu_release(void *ptr){
  current_page = MENU_PAGE;
  sprintf(strbuf,"page %d",MENU_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
}
/*******************************************************
 ******************** Menu Page callbacks **************
 *******************************************************/
void b_menu_home_release(void *ptr){
  current_page = HOME_PAGE;
  sprintf(strbuf,"page %d",HOME_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
  force_lcd_update = true;
}

void b_menu_minfo_release(void *ptr){
  sprintf(strbuf,"page %d",MINFO_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
  t_minfo_mid.setText(DEVICE_ID);
  t_minfo_fwver.setText(FW_VER);
}

void b_menu_cycle_release(void *ptr){
  sprintf(strbuf,"page %d",CYCLE_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
  
  //sprintf(strbuf,"%d", control_interval);
  t_cycle_interval.setValue(control_interval);
}

void loadConfigPageFields(){
  for(int x=0;x<SENSORS_PER_PAGE;x++){
    int sen_num = config_page_num*SENSORS_PER_PAGE + x;
    sen_num = sen_num < NUM_SENSORS ? sen_num : sen_num - NUM_SENSORS;
    sprintf(strbuf,"%.2f",sensor_upper_lim[sen_num]);
    t_config_sen_ulim[x].setText(strbuf);
    sprintf(strbuf,"%.2f",sensor_lower_lim[sen_num]);
    t_config_sen_llim[x].setText(strbuf);
    sprintf(strbuf,"%.2f",sensor_zero_off[sen_num]);
    t_config_sen_offset[x].setText(strbuf);
    sprintf(strbuf,"%.2f",sensor_thresh[sen_num]);
    t_config_sen_thresh[x].setText(strbuf);
    t_config_sen_name[x].setText(sensor_names[sen_num]);
  }
}

void navigateToConfigPage(){
  while(Serial2.available()) Serial2.read();
  sprintf(strbuf,"page %d",CONFIG_PAGE);
  sendCommand(strbuf);
  delay(200);
  while(Serial2.available()) Serial2.read();
  // Send again to ensure it sticks (Nextion may have been mid-transition)
  sendCommand(strbuf);
  delay(150);
  while(Serial2.available()) Serial2.read();
  loadConfigPageFields();
}

void b_menu_config_release(void *ptr){
  config_page_num = 0;
  // Wait for Nextion's own script to finish (it navigates to PASS_PAGE)
  delay(250);
  while(Serial2.available()) Serial2.read();
  // Pre-fill the correct password so Nextion's internal check will pass
  // (str_rep is 75 chars, safe for this command)
  sprintf(str_rep,"Config_pass.tpass0.txt=\"%s\"",auth_pass);
  sendCommand(str_rep);
  delay(50);
  while(Serial2.available()) Serial2.read();
  // Navigate directly to CONFIG_PAGE
  navigateToConfigPage();
  // Set pending flag in case navigation failed (main loop will retry)
  configNavPending = true;
  configNavStartMs = millis();
  configNavLastRetry = millis();
}

void b_menu_ctrl_release(void *ptr){
  current_page = CTRL_PAGE;
  sprintf(strbuf,"page %d",CTRL_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
  
  tmpu32 = (control_mode & (1<<0)) != 0;
  r_ctrl_auto.setValue(tmpu32);
  tmpu32 = (control_mode & (1<<1)) != 0;
  r_ctrl_manual.setValue(tmpu32);
  tmpu32 = (control_mode & (1<<2)) != 0;
  r_ctrl_off.setValue(tmpu32);
}

/*******************************************************
 ***************** Config Page callbacks ***************
 *******************************************************/
void b_config_save_release(void *ptr){
  configNavPending = false; // Config page reached successfully
  for(int x=0;x<SENSORS_PER_PAGE;x++){
    int sen_num = config_page_num*SENSORS_PER_PAGE + x;
    sen_num = sen_num < NUM_SENSORS ? sen_num : sen_num - NUM_SENSORS;
    t_config_sen_ulim[x].getText(strbuf,10);
    sensor_upper_lim[sen_num] = atof(strbuf);
    t_config_sen_llim[x].getText(strbuf,10);
    sensor_lower_lim[sen_num] = atof(strbuf);
    t_config_sen_offset[x].getText(strbuf,10);
    sensor_zero_off[sen_num] = atof(strbuf);
    t_config_sen_thresh[x].getText(strbuf,10);
    sensor_thresh[sen_num] = atof(strbuf);
  }

  //Update EEPROM
  for(int x=0;x<SENSORS_PER_PAGE;x++){
    int sen_num = config_page_num*SENSORS_PER_PAGE + x;
    sen_num = sen_num < NUM_SENSORS ? sen_num : sen_num - NUM_SENSORS;
    eeprom.writeBlock(EEP_SN0_ZERO_CAL_OFF+4*sen_num,(uint8_t*) &sensor_zero_off[sen_num],4);
    eeprom.writeBlock(EEP_SN0_UPPER_LIMIT+4*sen_num,(uint8_t*) &sensor_upper_lim[sen_num],4);
    eeprom.writeBlock(EEP_SN0_LOWER_LIMIT+4*sen_num,(uint8_t*) &sensor_lower_lim[sen_num],4);
    eeprom.writeBlock(EEP_SN0_THRESHOLD+4*sen_num,(uint8_t*) &sensor_thresh[sen_num],4);
  }
  update_sensor_params = true;
  //Go back
  current_page = MENU_PAGE;
  sprintf(strbuf,"page %d",MENU_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
}
void b_config_next_release(void *ptr){
  config_page_num++;
  if(config_page_num >= NUM_PAGES) config_page_num = 0;
  for(int x=0;x<SENSORS_PER_PAGE;x++){
    int sen_num = config_page_num*SENSORS_PER_PAGE + x;
    sen_num = sen_num < NUM_SENSORS ? sen_num : sen_num - NUM_SENSORS;
    sprintf(strbuf,"%.2f",sensor_upper_lim[sen_num]);
    t_config_sen_ulim[x].setText(strbuf);
    sprintf(strbuf,"%.2f",sensor_lower_lim[sen_num]);
    t_config_sen_llim[x].setText(strbuf);
    sprintf(strbuf,"%.2f",sensor_zero_off[sen_num]);
    t_config_sen_offset[x].setText(strbuf);
    sprintf(strbuf,"%.2f",sensor_thresh[sen_num]);
    t_config_sen_thresh[x].setText(strbuf);
    t_config_sen_name[x].setText(sensor_names[sen_num]);
}
}
/*******************************************************
 ***************** Cycle Page callbacks ****************
 *******************************************************/
void b_cycle_save_release(void *ptr){
  t_cycle_interval.getValue(&tmpu32);
  control_interval = tmpu32;
  if(control_interval > 60)
    control_interval = 60;
  //Update EEPROM
  eeprom.writeByte(EEP_CONTROL_INTERVAL,control_interval);
  //Go back
  current_page = MENU_PAGE;
  sprintf(strbuf,"page %d",MENU_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
}

/*******************************************************
 *************** Control Page callbacks ****************
 *******************************************************/
void b_ctrl_save_release(void *ptr){
  //Get mode info
  r_ctrl_auto.getValue(&tmpu32);
  if(tmpu32)
    control_mode = 1<<0;
  r_ctrl_manual.getValue(&tmpu32);
  if(tmpu32)
    control_mode = 1<<1;
  r_ctrl_off.getValue(&tmpu32);
  if(tmpu32)
    control_mode = 1<<2;

  current_page = MENU_PAGE;
  sprintf(strbuf,"page %d",MENU_PAGE);
  sendCommand(strbuf);
  recvRetCommandFinished();
}
/*******************************************************
 *************** Password Page callbacks ***************
 *******************************************************/
void b_pass_enter_release(void *ptr){
  t_pass_pass.getText(strbuf,7);
  int len = 0;
  while(strbuf[len] != '\0')
    len++;
  if(len != 4){
    sprintf(strbuf,"page %d",WPASS_PAGE);
    sendCommand(strbuf);
    recvRetCommandFinished();
  }
  else{
    bool wrong_pass = false;
    for(int k = 0;k<4;k++)
      if(strbuf[k] != auth_pass[k])
        wrong_pass = true;
    if(wrong_pass){
      sprintf(strbuf,"page %d",WPASS_PAGE);
      sendCommand(strbuf);
      recvRetCommandFinished();
    }
    else{
  navigateToConfigPage();
    }
  }
}

NexTouch *nex_listen_list[] = {
  &b_config_home,
  &b_config_save,
  &b_config_next,
  &b_cycle_home,
  &b_cycle_save,
  &b_ctrl_home,
  &b_ctrl_save,
  &b_home_menu,
  &b_menu_home,
  &b_menu_minfo,
  &b_menu_config,
  &b_menu_cycle,
  &b_menu_ctrl,
  &b_minfo_home,
  &b_pass_enter,
  NULL
};
#endif
