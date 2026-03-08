#ifndef NEXTION_OBJECTS_H
#define NEXTION_OBJECTS_H
#include "Nextion.h"
#include "Sys_Variables.h"

//Nextion Page IDs
#define LOGO_PAGE                0    // Logo
#define HOME_PAGE                1    // Home
#define MENU_PAGE                2    // Menu
#define MINFO_PAGE               3    // Machine Info
#define CYCLE_PAGE               4    // Interval
#define PASS_PAGE                5    // Password
#define WPASS_PAGE               6    // Wpass
#define CONFIG_PAGE              7    // Configuration
#define CTRL_PAGE                8    // Control
/*************************************
 **************Page objects***********
 *************************************/
NexPage p_logo                    = NexPage(LOGO_PAGE                ,0,"Intro");
NexPage p_home                    = NexPage(HOME_PAGE                ,0,"Home");
NexPage p_menu                    = NexPage(MENU_PAGE                ,0,"Menu");
NexPage p_minfo                   = NexPage(MINFO_PAGE               ,0,"Info");
NexPage p_cycle                   = NexPage(CYCLE_PAGE               ,0,"Interval");
NexPage p_pass                    = NexPage(PASS_PAGE                ,0,"Config_pass");
NexPage p_wpass                   = NexPage(WPASS_PAGE               ,0,"Wpass");
NexPage p_config                  = NexPage(CONFIG_PAGE              ,0,"Configuration");
NexPage p_ctrl                    = NexPage(CTRL_PAGE                ,0,"Control");

/*************************************
 *************Button objects**********
 *************************************/
NexButton b_config_home           = NexButton(CONFIG_PAGE         ,3  ,"b0");
NexButton b_config_save           = NexButton(CONFIG_PAGE         ,5  ,"b2");
NexButton b_config_back           = NexButton(CONFIG_PAGE         ,4  ,"b1");
NexButton b_config_next           = NexButton(CONFIG_PAGE         ,29 ,"b3");
NexButton b_cycle_home            = NexButton(CYCLE_PAGE          ,3  ,"b0");
NexButton b_cycle_save            = NexButton(CYCLE_PAGE          ,5  ,"b2");
NexButton b_cycle_back            = NexButton(CYCLE_PAGE          ,4  ,"b1");
NexButton b_home_menu             = NexButton(HOME_PAGE           ,2  ,"b1");
NexButton b_menu_home             = NexButton(MENU_PAGE           ,2  ,"b1");
NexButton b_menu_minfo            = NexButton(MENU_PAGE           ,3  ,"b3");
NexButton b_menu_cycle            = NexButton(MENU_PAGE           ,6  ,"b6");
NexButton b_menu_config           = NexButton(MENU_PAGE           ,5  ,"b5");
NexButton b_menu_ctrl             = NexButton(MENU_PAGE           ,4  ,"b4");
NexButton b_minfo_home            = NexButton(MINFO_PAGE          ,2  ,"b0");
NexButton b_minfo_back            = NexButton(MINFO_PAGE          ,3  ,"b1");
NexButton b_pass_enter            = NexButton(PASS_PAGE           ,3  ,"b1");
NexButton b_ctrl_home             = NexButton(CTRL_PAGE           ,10 ,"b0");
NexButton b_ctrl_save             = NexButton(CTRL_PAGE           ,8  ,"b2");
NexButton b_ctrl_back             = NexButton(CTRL_PAGE           ,9  ,"b1");


/*************************************
 *************Textbox objects**********
 *************************************/
NexText t_config_sen_ulim[SENSORS_PER_PAGE] =
  {NexText(CONFIG_PAGE            ,1  ,"tconf0"),
   NexText(CONFIG_PAGE            ,8  ,"tconf3"),
   NexText(CONFIG_PAGE            ,11 ,"tconf7"),
   NexText(CONFIG_PAGE            ,14 ,"tconf10")};
NexText t_config_sen_llim[SENSORS_PER_PAGE] =
  {NexText(CONFIG_PAGE            ,6  ,"tconf1"),
   NexText(CONFIG_PAGE            ,9  ,"tconf4"),
   NexText(CONFIG_PAGE            ,12 ,"tconf8"),
   NexText(CONFIG_PAGE            ,15 ,"tconf11")};
NexText t_config_sen_offset[SENSORS_PER_PAGE] =
  {NexText(CONFIG_PAGE            ,7  ,"tconf2"),
   NexText(CONFIG_PAGE            ,10 ,"tconf6"),
   NexText(CONFIG_PAGE            ,13 ,"tconf9"),
   NexText(CONFIG_PAGE            ,16 ,"tconf12")};
NexText t_config_sen_thresh[SENSORS_PER_PAGE] =
  {NexText(CONFIG_PAGE            ,24 ,"tconf20"),
   NexText(CONFIG_PAGE            ,25 ,"tconf21"),
   NexText(CONFIG_PAGE            ,26 ,"tconf22"),
   NexText(CONFIG_PAGE            ,27 ,"tconf23")};
NexText t_config_sen_name[SENSORS_PER_PAGE] =
  {NexText(CONFIG_PAGE            ,17 ,"tconf13"),
   NexText(CONFIG_PAGE            ,18 ,"tconf14"),
   NexText(CONFIG_PAGE            ,19 ,"tconf15"),
   NexText(CONFIG_PAGE            ,20 ,"tconf16")};
NexText t_home_sen_val[SENSORS_PER_PAGE] =
  {NexText(HOME_PAGE              ,4 ,"t0"),
   NexText(HOME_PAGE              ,9 ,"t2"),
   NexText(HOME_PAGE              ,8 ,"t1"),
   NexText(HOME_PAGE              ,10 ,"t3")};
NexText t_home_sen_name[SENSORS_PER_PAGE] =
  {NexText(HOME_PAGE              ,15 ,"t4"),
   NexText(HOME_PAGE              ,16 ,"t6"),
   NexText(HOME_PAGE              ,17 ,"t7"),
   NexText(HOME_PAGE              ,18 ,"t8")};
NexText t_home_sen_unit[SENSORS_PER_PAGE] =
  {NexText(HOME_PAGE              ,19 ,"t9"),
   NexText(HOME_PAGE              ,21 ,"t11"),
   NexText(HOME_PAGE              ,20 ,"t10"),
   NexText(HOME_PAGE              ,22 ,"t12")};
NexText t_minfo_mid                   = NexText(MINFO_PAGE             ,9  ,"t6");
NexText t_minfo_fwver                 = NexText(MINFO_PAGE             ,10 ,"t7");
NexText t_pass_pass                   = NexText(PASS_PAGE              ,5  ,"tpass0");

/*************************************
 *************Number objects***********
 *************************************/
NexNumber t_cycle_interval            = NexNumber(CYCLE_PAGE           ,6  ,"ncycle0");

/*************************************
 **********Radio Button objects********
 *************************************/
NexRadio r_ctrl_auto                  = NexRadio(CTRL_PAGE           ,2  ,"r0");
NexRadio r_ctrl_manual                = NexRadio(CTRL_PAGE           ,3  ,"r1");
NexRadio r_ctrl_off                   = NexRadio(CTRL_PAGE           ,4  ,"r2");

/*************************************
 **************Image objects***********
 *************************************/
NexPicture p_sen_thr [SENSORS_PER_PAGE] =
  {NexPicture(HOME_PAGE           ,11 ,"p5"),
   NexPicture(HOME_PAGE           ,12 ,"p7"),
   NexPicture(HOME_PAGE           ,13 ,"p9"),
   NexPicture(HOME_PAGE           ,14 ,"p11")};

/*************************************
 **************Picture IDs***********
 *************************************/
#define RED_PIC                  12
#define GREEN_PIC                11

/*************************************
 ***** Date/Time display (Home) *******
 * Add a Text component named "tdt"  *
 * (component ID 23) on the Home page *
 * in Nextion Editor.                 *
 *************************************/
NexText t_home_datetime = NexText(HOME_PAGE, 23, "tdt");

#endif
