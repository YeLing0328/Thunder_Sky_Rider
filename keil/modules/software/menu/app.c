/*******************************************************************************
  * @锟斤拷锟斤拷      锟斤拷 wangming
  * @wechat    :DeepCoderMing
  * @qq      锟斤拷 3201935299
  * @锟斤拷锟斤拷      锟斤拷 2025锟斤拷05锟斤拷01锟斤拷
  * @锟斤拷权锟斤拷锟斤拷  锟斤拷 锟斤拷锟斤拷锟轿匡拷学习锟斤拷未锟斤拷锟斤拷锟斤拷锟斤拷止锟斤拷锟斤拷
********************************************************************************/
#include "ti_msp_dl_config.h"
#include "OS_System.h"
#include "hal_led.h"
#include "hal_key.h"
#include "drv_oled.h"
#include "hal_beep.h"
#include "app.h"
#include "hal_encode.h"
#include "stdio.h"
#include "string.h"
#include <stdlib.h>
#include "hal_uart.h"
#include "hal_timer.h" 
#include "mt_test.h"
#include "hal_jy62.h"
#include "hal_gray.h"
#include "hal_at24c02.h"
#include "hal_delay.h"
#include "mt_flag.h"
#include "user_interrupt.h"
#include "math.h"
#include "2024DS_Duty.h"
#include "imu_filter.h"                  // Device header

static void KeyEventHandle(KEY_VALUE_TYPEDEF keys);

static void gnlMenu_Desktop1CBS(void);
static void gnlMenu_Desktop2CBS(void);
static void gnlMenu_Desktop3CBS(void);

static void menuInit(void);

static void stg1Menu_MainMenuCBS(void);
static void stg1Menu_Para1CBS(void);
static void stg1Menu_Para2CBS(void);
static void stg1Menu_Para3CBS(void);
static void stg1Menu_Para4CBS(void);
static void stg1Menu_Para5CBS(void);
static void stg1Menu_Para6CBS(void);
static void stg1Menu_Para7CBS(void);
static void stg1Menu_Para8CBS(void);
static void stg1Menu_Para9CBS(void);


static void stg2Menu_MainMenuCBS(void);
static void stg2Menu_Para1CBS(void);
static void stg2Menu_Para2CBS(void);
static void stg2Menu_Para3CBS(void);
static void stg2Menu_Para4CBS(void);
static void stg2Menu_Para5CBS(void);
static void stg2Menu_Para6CBS(void);
static void stg2Menu_Para7CBS(void);

static void stg3Menu_MainMenuCBS(void);
static void stg3Menu_Para1CBS(void);
static void stg3Menu_Para2CBS(void);
static void stg3Menu_Para3CBS(void);
static void stg3Menu_Para4CBS(void);
static void stg3Menu_Para5CBS(void);
static void stg3Menu_Para6CBS(void);
static void stg3Menu_Para7CBS(void);
static void stg3Menu_Para8CBS(void);
static void TaskMenu_Start(unsigned char task);
stu_mode_menu *pModeMenu;		//系统锟斤拷前执锟叫菜碉拷锟侥结构锟斤拷指锟斤拷 

static void hal_Oled_Clear(void)
{
	OLED_CLS();
}

/***锟斤拷锟斤拷**/
//锟剿碉拷唯一ID锟斤拷
//锟斤拷前锟剿碉拷锟斤拷位锟斤拷锟斤拷息
//指锟斤拷前模式锟斤拷锟斤拷
//锟斤拷前模式锟铰碉拷锟斤拷应锟斤拷锟斤拷
//刷锟斤拷锟斤拷锟斤拷示锟斤拷锟斤拷
//预锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟?
//锟斤拷锟斤拷值,0xFF锟斤拷锟斤拷锟睫帮拷锟斤拷锟斤拷锟斤拷
//指锟斤拷锟斤拷一锟斤拷选锟斤拷
//指锟斤拷锟斤拷一锟斤拷选锟斤拷
//指锟津父硷拷锟剿碉拷
//指锟斤拷锟接硷拷锟剿碉拷
 
//锟斤拷始锟斤拷锟斤拷锟斤拷说锟斤拷锟揭伙拷锟斤拷说锟斤拷锟?锟斤拷通模式锟剿碉拷
stu_mode_menu generalModeMenu[GNL_MENU_SUM] = //锟斤拷锟斤拷峁癸拷锟斤拷锟斤拷椋拷锟斤拷医锟斤拷谐锟绞硷拷锟?
{
	{GNL_MENU_DESKTOP1,DESKTOP_MENU_POS,"Desktop1",gnlMenu_Desktop1CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},
	{GNL_MENU_DESKTOP2,DESKTOP_MENU_POS,"Desktop2",gnlMenu_Desktop2CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},
	{GNL_MENU_DESKTOP3,DESKTOP_MENU_POS,"Desktop3",gnlMenu_Desktop3CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	//锟剿碉拷唯一ID锟斤拷  锟剿碉拷位锟斤拷锟斤拷息锟斤拷锟斤拷枚锟劫憋拷锟斤拷锟斤拷锟街凤拷指锟斤拷 锟斤拷锟斤拷说锟斤拷拇锟斤拷锟斤拷锟斤拷锟?      
};	

//锟斤拷1锟斤拷锟斤拷始锟斤拷锟斤拷锟矫菜碉拷锟斤拷一锟斤拷锟剿碉拷锟斤拷 锟结构锟斤拷锟斤拷锟斤拷 锟斤拷锟矫菜碉拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟叫憋拷
stu_mode_menu settingModeMenu1[STG1_MENU_SUM] = 
{
	{STG1_MENU_MAIN_SETTING,STG_MENU_POS,"Main Menu1",stg1Menu_MainMenuCBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA1,STG_SUB_2_MENU_POS,"1. pos_out_limH",stg1Menu_Para1CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA2,STG_SUB_2_MENU_POS,"2. pos_out_limL",stg1Menu_Para2CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA3,STG_SUB_2_MENU_POS,"3. speed_adjust",stg1Menu_Para3CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA4,STG_SUB_2_MENU_POS,"4. theta_limit ",stg1Menu_Para4CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA5,STG_SUB_2_MENU_POS,"5. pos_boudary ",stg1Menu_Para5CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA6,STG_SUB_2_MENU_POS,"6. turn_kp ",stg1Menu_Para6CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA7,STG_SUB_2_MENU_POS,"7. sleep_time ",stg1Menu_Para7CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	//
	{STG1_MENU_PARA8,STG_SUB_2_MENU_POS,"8. yaw_track_kp ",stg1Menu_Para8CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG1_MENU_PARA9,STG_SUB_2_MENU_POS,"9. yaw_track_kd ",stg1Menu_Para9CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
};

//锟斤拷2锟斤拷锟斤拷始锟斤拷锟斤拷锟矫菜碉拷锟斤拷一锟斤拷锟剿碉拷锟斤拷 锟结构锟斤拷锟斤拷锟斤拷 锟斤拷锟矫菜碉拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟叫憋拷
stu_mode_menu settingModeMenu2[STG2_MENU_SUM] = 
{
	{STG2_MENU_MAIN_SETTING,STG_MENU_POS,"Main Menu2",stg2Menu_MainMenuCBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG2_MENU_PARA1,STG_SUB_2_MENU_POS,"1. task1",stg2Menu_Para1CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	//锟斤拷位锟斤拷锟斤拷
	{STG2_MENU_PARA2,STG_SUB_2_MENU_POS,"2. task2",stg2Menu_Para2CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	//锟斤拷铅锟绞匡拷锟斤拷锟剿呈憋拷锟揭伙拷锟?
	{STG2_MENU_PARA3,STG_SUB_2_MENU_POS,"3. task3",stg2Menu_Para3CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0}, //锟截斤拷锟斤拷锟斤拷锟斤拷顺时锟斤拷一锟斤拷
	{STG2_MENU_PARA4,STG_SUB_2_MENU_POS,"4. task4 ",stg2Menu_Para4CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG2_MENU_PARA5,STG_SUB_2_MENU_POS,"5. Dire ",stg2Menu_Para5CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG2_MENU_PARA5,STG_SUB_2_MENU_POS,"6. Clear ",stg2Menu_Para6CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},
	{STG2_MENU_PARA5,STG_SUB_2_MENU_POS,"7. Orignal ",stg2Menu_Para7CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
};

//锟斤拷2锟斤拷锟斤拷始锟斤拷锟斤拷锟矫菜碉拷锟斤拷一锟斤拷锟剿碉拷锟斤拷 锟结构锟斤拷锟斤拷锟斤拷 锟斤拷锟矫菜碉拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟叫憋拷
stu_mode_menu settingModeMenu3[STG3_MENU_SUM] = 
{
	{STG3_MENU_MAIN_SETTING,STG_MENU_POS,"Main Menu3",stg3Menu_MainMenuCBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA1,STG_SUB_2_MENU_POS,"1. A_x",stg3Menu_Para1CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA2,STG_SUB_2_MENU_POS,"2. A_y",stg3Menu_Para2CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA3,STG_SUB_2_MENU_POS,"3. B_x",stg3Menu_Para3CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA4,STG_SUB_2_MENU_POS,"4. B_y",stg3Menu_Para4CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA5,STG_SUB_2_MENU_POS,"5. C_x",stg3Menu_Para5CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA5,STG_SUB_2_MENU_POS,"6. C_y",stg3Menu_Para6CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA5,STG_SUB_2_MENU_POS,"7. D_x",stg3Menu_Para7CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	{STG3_MENU_PARA5,STG_SUB_2_MENU_POS,"8. D_y",stg3Menu_Para8CBS,SCREEN_CMD_RESET,0,0xFF,0,0,0,0},	
	
	
};

void AppInit(void)
{
	menuInit();    //锟斤拷锟斤拷要锟斤拷始锟斤拷锟斤拷锟斤拷锟杰斤拷锟剿碉拷锟斤拷示为锟斤拷锟斤拷说锟?

	hal_KeyScanCBSRegister(KeyEventHandle);

}

//锟剿碉拷锟斤拷始锟斤拷锟斤拷锟斤拷 实锟街菜碉拷双锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷
static void menuInit(void)
{
	unsigned char i;
	/*锟斤拷锟斤拷锟斤拷锟斤拷锟铰达拷锟斤拷顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷*/
	//锟窖第讹拷锟斤拷锟接菜碉拷锟叫憋拷锟轿筹拷循锟斤拷双锟斤拷锟斤拷锟斤拷锟斤拷式锟斤拷锟斤拷锟斤拷锟斤拷锟?
	//锟斤拷锟斤拷锟酵凤拷锟轿诧拷锟斤拷锟斤拷锟斤拷锟?
	settingModeMenu1[1].pLase = &settingModeMenu1[STG1_MENU_SUM-1];	//settingModeMenu1[1].pLase锟斤拷锟斤拷一锟斤拷选锟斤拷
	settingModeMenu1[1].pNext = &settingModeMenu1[2];	//settingModeMenu1[1].pNext锟斤拷锟斤拷一锟斤拷选锟斤拷
	settingModeMenu1[1].pParent = &settingModeMenu1[STG1_MENU_MAIN_SETTING];	//settingModeMenu1[1].pParent锟侥革拷锟斤拷锟剿碉拷

	//锟斤拷锟斤拷锟矫菜碉拷锟侥第讹拷锟斤拷锟斤拷始锟斤拷锟斤拷 锟斤拷一锟斤拷锟斤拷锟斤拷锟剿碉拷页锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷锟斤拷锟剿碉拷
	for(i=2; i<STG1_MENU_SUM-1; i++)
	{
		settingModeMenu1[i].pLase = &settingModeMenu1[i-1];
		settingModeMenu1[i].pNext = &settingModeMenu1[i+1];
		settingModeMenu1[i].pParent = &settingModeMenu1[STG1_MENU_MAIN_SETTING];
	}	
	
	//锟斤拷锟斤拷锟轿诧拷锟酵凤拷锟斤拷锟斤拷锟斤拷锟?锟斤拷锟矫菜碉拷锟斤拷锟斤拷锟揭伙拷锟窖★拷锟?锟斤拷锟斤拷一锟斤拷选锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷锟斤拷锟剿碉拷
	settingModeMenu1[STG1_MENU_SUM-1].pLase = &settingModeMenu1[i-1];
	settingModeMenu1[STG1_MENU_SUM-1].pNext = &settingModeMenu1[1];
	settingModeMenu1[STG1_MENU_SUM-1].pParent = &settingModeMenu1[STG1_MENU_MAIN_SETTING];	
	//锟斤拷锟较达拷锟斤拷实锟斤拷循锟斤拷双锟斤拷锟斤拷锟斤拷,顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷	
	/*锟斤拷锟斤拷锟斤拷锟斤拷锟较达拷锟斤拷顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷*/

	/*锟斤拷锟斤拷锟斤拷锟斤拷锟铰达拷锟斤拷顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷*/
	//锟窖第讹拷锟斤拷锟接菜碉拷锟叫憋拷锟轿筹拷循锟斤拷双锟斤拷锟斤拷锟斤拷锟斤拷式锟斤拷锟斤拷锟斤拷锟斤拷锟?
	//锟斤拷锟斤拷锟酵凤拷锟轿诧拷锟斤拷锟斤拷锟斤拷锟?
	settingModeMenu2[1].pLase = &settingModeMenu2[STG2_MENU_SUM-1];	//settingModeMenu1[1].pLase锟斤拷锟斤拷一锟斤拷选锟斤拷
	settingModeMenu2[1].pNext = &settingModeMenu2[2];	//settingModeMenu1[1].pNext锟斤拷锟斤拷一锟斤拷选锟斤拷
	settingModeMenu2[1].pParent = &settingModeMenu2[STG2_MENU_MAIN_SETTING];	//settingModeMenu1[1].pParent锟侥革拷锟斤拷锟剿碉拷

	//锟斤拷锟斤拷锟矫菜碉拷锟侥第讹拷锟斤拷锟斤拷始锟斤拷锟斤拷 锟斤拷一锟斤拷锟斤拷锟斤拷锟剿碉拷页锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷锟斤拷锟剿碉拷
	for(i=2; i<STG2_MENU_SUM-1; i++)
	{
		settingModeMenu2[i].pLase = &settingModeMenu2[i-1];
		settingModeMenu2[i].pNext = &settingModeMenu2[i+1];
		settingModeMenu2[i].pParent = &settingModeMenu2[STG2_MENU_MAIN_SETTING];
	}	
	
	//锟斤拷锟斤拷锟轿诧拷锟酵凤拷锟斤拷锟斤拷锟斤拷锟?锟斤拷锟矫菜碉拷锟斤拷锟斤拷锟揭伙拷锟窖★拷锟?锟斤拷锟斤拷一锟斤拷选锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷锟斤拷锟剿碉拷
	settingModeMenu2[STG2_MENU_SUM-1].pLase = &settingModeMenu2[i-1];
	settingModeMenu2[STG2_MENU_SUM-1].pNext = &settingModeMenu2[1];
	settingModeMenu2[STG2_MENU_SUM-1].pParent = &settingModeMenu2[STG2_MENU_MAIN_SETTING];	
	//锟斤拷锟较达拷锟斤拷实锟斤拷循锟斤拷双锟斤拷锟斤拷锟斤拷,顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷	
	/*锟斤拷锟斤拷锟斤拷锟斤拷锟较达拷锟斤拷顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷*/
	
	/*锟斤拷锟斤拷锟斤拷锟斤拷锟铰达拷锟斤拷顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷*/
	//锟窖第讹拷锟斤拷锟接菜碉拷锟叫憋拷锟轿筹拷循锟斤拷双锟斤拷锟斤拷锟斤拷锟斤拷式锟斤拷锟斤拷锟斤拷锟斤拷锟?
	//锟斤拷锟斤拷锟酵凤拷锟轿诧拷锟斤拷锟斤拷锟斤拷锟?
	settingModeMenu3[1].pLase = &settingModeMenu3[STG3_MENU_SUM-1];	//settingModeMenu1[1].pLase锟斤拷锟斤拷一锟斤拷选锟斤拷
	settingModeMenu3[1].pNext = &settingModeMenu3[2];	//settingModeMenu1[1].pNext锟斤拷锟斤拷一锟斤拷选锟斤拷
	settingModeMenu3[1].pParent = &settingModeMenu3[STG3_MENU_MAIN_SETTING];	//settingModeMenu1[1].pParent锟侥革拷锟斤拷锟剿碉拷

	//锟斤拷锟斤拷锟矫菜碉拷锟侥第讹拷锟斤拷锟斤拷始锟斤拷锟斤拷 锟斤拷一锟斤拷锟斤拷锟斤拷锟剿碉拷页锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷锟斤拷锟剿碉拷
	for(i=2; i<STG3_MENU_SUM-1; i++)
	{
		settingModeMenu3[i].pLase = &settingModeMenu3[i-1];
		settingModeMenu3[i].pNext = &settingModeMenu3[i+1];
		settingModeMenu3[i].pParent = &settingModeMenu3[STG3_MENU_MAIN_SETTING];
	}	
	
	//锟斤拷锟斤拷锟轿诧拷锟酵凤拷锟斤拷锟斤拷锟斤拷锟?锟斤拷锟矫菜碉拷锟斤拷锟斤拷锟揭伙拷锟窖★拷锟?锟斤拷锟斤拷一锟斤拷选锟斤拷 锟斤拷一锟斤拷选锟斤拷 锟斤拷锟斤拷锟剿碉拷
	settingModeMenu3[STG3_MENU_SUM-1].pLase = &settingModeMenu3[i-1];
	settingModeMenu3[STG3_MENU_SUM-1].pNext = &settingModeMenu3[1];
	settingModeMenu3[STG3_MENU_SUM-1].pParent = &settingModeMenu3[STG3_MENU_MAIN_SETTING];	
	//锟斤拷锟较达拷锟斤拷实锟斤拷循锟斤拷双锟斤拷锟斤拷锟斤拷,顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷	
	/*锟斤拷锟斤拷锟斤拷锟斤拷锟较达拷锟斤拷顺锟斤拷锟杰碉拷锟斤拷锟斤拷锟斤拷锟斤拷*/	
	
	
	//系统锟斤拷前执锟叫菜碉拷锟侥结构锟斤拷指锟斤拷指锟斤拷 锟斤拷通模式锟斤拷锟斤拷锟斤拷说锟?然锟斤拷涂锟斤拷愿谋锟斤拷锟酵Ｊ斤拷锟斤拷锟斤拷锟剿碉拷锟斤拷牟锟斤拷锟?
	pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];	//锟斤拷锟斤拷锟较碉拷锟斤拷示锟侥菜碉拷锟斤拷锟斤拷为锟斤拷锟斤拷锟斤拷示
	pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;	//锟斤拷锟斤拷刷锟铰斤拷锟斤拷锟街撅拷锟斤拷锟斤拷锟斤拷锟斤拷锟剿拷锟饺拷锟斤拷锟経I
	//锟斤拷锟叫达拷锟斤拷锟斤拷实锟斤拷写锟斤拷锟斤拷锟斤拷锟绞硷拷锟斤拷锟斤拷锟斤拷锟揭诧拷锟斤拷锟斤拷值锟斤拷锟斤拷为锟斤拷锟斤拷锟斤拷通模式锟斤拷锟斤拷锟斤拷说锟绞憋拷锟斤拷丫锟斤拷锟斤拷锟斤拷锟绞硷拷锟轿拷锟絊CREEN_CMD_RESET
}


int key_count;    //锟斤拷锟斤拷值
char stop_task = 0;
static unsigned char debug_task_start = 0;

float pwm_x0 = 1950,pwm_y0 = 1050;	//锟斤拷位位锟矫碉拷pwm
float pwm_x1 = 1950,pwm_y1 = 1050;	//锟杰憋拷锟斤拷锟较角碉拷锟絧wm
float pwm_x2 = 1950,pwm_y2 = 1050;	//锟杰憋拷锟斤拷锟铰角碉拷锟絧wm
char Beep_toggle_flag = 0;
#define OLED_TEXT_COLS   21
#define OLED_TEXT_TAIL_X (OLED_TEXT_COLS * 6)

static void TaskMenu_Start(unsigned char task)
{
	if((task < 1) || (task > 4))
	{
		return;
	}

	Flag_Init();
	Num2 = 0;
	task_num = task;
	debug_task_start = task;
	Flag.task_start = 2;
	Flag.beep_on = 0;
	hal_BeepOFF();
	switch(task)
	{
		case 1:
			DS2024_duty1();
		break;
		case 2:
			DS2024_duty2();
		break;
		case 3:
			DS2024_duty3();
		break;
		case 4:
			DS2024_duty4();
		break;
		default:
		break;
	}
	pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
	pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
}

static void oled_line_blank(char line[])
{
	unsigned char i;
	for(i=0; i<OLED_TEXT_COLS; i++)
	{
		line[i] = ' ';
	}
	line[OLED_TEXT_COLS] = '\0';
}

static void oled_line_put_text(char line[], unsigned char pos, const char *text)
{
	unsigned char i = 0;
	if((line == 0) || (text == 0) || (pos >= OLED_TEXT_COLS))
	{
		return;
	}
	while((text[i] != '\0') && ((pos + i) < OLED_TEXT_COLS))
	{
		line[pos + i] = text[i];
		i++;
	}
}

static void oled_line_put_int(char line[], unsigned char pos, unsigned char width, int value)
{
	char tmp[10];
	unsigned char len = 0;
	unsigned char need;
	unsigned char i;
	unsigned char neg = 0;
	unsigned long mag;

	if((line == 0) || (width == 0) || (pos >= OLED_TEXT_COLS))
	{
		return;
	}
	if((pos + width) > OLED_TEXT_COLS)
	{
		width = OLED_TEXT_COLS - pos;
	}

	if(value < 0)
	{
		neg = 1;
		mag = (unsigned long)(-(long)value);
	}
	else
	{
		mag = (unsigned long)value;
	}

	do
	{
		tmp[len++] = (char)('0' + (mag % 10));
		mag /= 10;
	}while((mag > 0) && (len < (unsigned char)sizeof(tmp)));

	need = len + neg;
	if(need > width)
	{
		for(i=0; i<width; i++)
		{
			line[pos + i] = '#';
		}
		return;
	}

	for(i=0; i<width; i++)
	{
		line[pos + i] = ' ';
	}
	i = width;
	while(len > 0)
	{
		line[pos + --i] = tmp[--len];
	}
	if(neg)
	{
		line[pos + --i] = '-';
	}
}

static void oled_line_write(unsigned char y, char line[])
{
	display_6_8_string(0, y, line);
	LCD_clear_L(OLED_TEXT_TAIL_X, y);
}

static unsigned char oled_gray_left_count(void)
{
	return gray_state.gray.bit1 + gray_state.gray.bit2 + gray_state.gray.bit3;
}

static unsigned char oled_gray_center_count(void)
{
	return gray_state.gray.bit4 + gray_state.gray.bit5;
}

static unsigned char oled_gray_right_count(void)
{
	return gray_state.gray.bit6 + gray_state.gray.bit7 + gray_state.gray.bit8;
}

static void oled_line_put_gray_bits(char line[], unsigned char pos)
{
	if((line == 0) || ((pos + 8) > OLED_TEXT_COLS))
	{
		return;
	}
	line[pos + 0] = gray_state.gray.bit1 ? '1' : '0';
	line[pos + 1] = gray_state.gray.bit2 ? '1' : '0';
	line[pos + 2] = gray_state.gray.bit3 ? '1' : '0';
	line[pos + 3] = gray_state.gray.bit4 ? '1' : '0';
	line[pos + 4] = gray_state.gray.bit5 ? '1' : '0';
	line[pos + 5] = gray_state.gray.bit6 ? '1' : '0';
	line[pos + 6] = gray_state.gray.bit7 ? '1' : '0';
	line[pos + 7] = gray_state.gray.bit8 ? '1' : '0';
}
static void oled_desktop1_draw_static(void)
{
	char line[OLED_TEXT_COLS + 1];
	oled_line_blank(line);
	oled_line_put_text(line, 0, "OLED TEST 0.96IN");
	oled_line_write(0, line);

	oled_line_blank(line);
	oled_line_put_text(line, 0, "OBS:GW8 ADC");
	oled_line_write(7, line);
}

static void oled_desktop1_update_row(unsigned char row)
{
	char line[OLED_TEXT_COLS + 1];
	unsigned char left_count;
	unsigned char center_count;
	unsigned char right_count;

	oled_line_blank(line);
	switch(row)
	{
		case 1:
			oled_line_put_text(line, 0, "V L:");
			oled_line_put_int(line, 4, 4, (int)smartcar_imu.left_motor_speed_cmps);
			oled_line_put_text(line, 9, "R:");
			oled_line_put_int(line, 11, 4, (int)smartcar_imu.right_motor_speed_cmps);
			oled_line_put_text(line, 16, "cm/s");
		break;
		case 2:
			oled_line_put_text(line, 0, "T L:");
			oled_line_put_int(line, 4, 4, (int)v_target_l);
			oled_line_put_text(line, 9, "R:");
			oled_line_put_int(line, 11, 4, (int)v_target_r);
			oled_line_put_text(line, 16, "cm/s");
		break;
		case 3:
			oled_line_put_text(line, 0, "D:");
			oled_line_put_int(line, 2, 5, (int)distance_inter);
			oled_line_put_text(line, 8, "Y:");
			oled_line_put_int(line, 10, 5, (int)imu.yaw);
			oled_line_put_text(line, 16, "S:");
			oled_line_put_int(line, 18, 3, (int)speed_setup);
		break;
		case 4:
			oled_line_put_text(line, 0, "F C:");
			oled_line_put_int(line, 4, 1, Flag.Start_Car);
			oled_line_put_text(line, 6, "T:");
			oled_line_put_int(line, 8, 1, task_num);
			oled_line_put_text(line, 10, "P1:");
			oled_line_put_int(line, 13, 2, Param.Send1_Step);
			oled_line_put_text(line, 16, "Q:");
			oled_line_put_int(line, 18, 1, debug_task_start);
		break;
		case 5:
			oled_line_put_text(line, 0, "G:");
			oled_line_put_gray_bits(line, 2);            /* 8 bits: pos 2..9 */
			oled_line_put_text(line, 11, "S");
			oled_line_put_int(line, 12, 4, (int)gray_state.state);
		break;
		case 6:
            oled_line_put_text(line, 0, "C L:");
            oled_line_put_int(line, 4, 4, NEncoder.left_motor_cnt);
            oled_line_put_text(line, 9, "R:");
            oled_line_put_int(line, 11, 4, NEncoder.right_motor_cnt);
        break;
		default:
			return;
	}
	oled_line_write(row, line);
}
//锟斤拷锟斤拷1锟剿碉拷锟斤拷锟斤拷锟斤拷
static void gnlMenu_Desktop1CBS(void)
{
	unsigned char keys;
	unsigned char i;
	static uint8_t oled_update_row = 1;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)//状态为刷锟斤拷时锟斤拷锟斤拷锟斤拷锟斤拷
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;//锟铰次诧拷刷锟斤拷锟剿ｏ拷刷锟斤拷一锟斤拷
		pModeMenu->keyVal = 0xFF;//锟斤拷始锟斤拷为没锟叫帮拷锟斤拷锟斤拷锟斤拷
		oled_update_row = 1;

		hal_Oled_Clear();
		oled_desktop1_draw_static();
		for(i=1; i<=6; i++)
		{
			oled_desktop1_update_row(i);
		}
	}

	oled_desktop1_update_row(oled_update_row);
	oled_update_row++;
	if(oled_update_row > 6)
	{
		oled_update_row = 1;
	}

	//锟斤拷锟铰达拷锟斤拷锟斤拷锟斤拷锟斤拷说锟斤拷锟斤拷锟斤拷锟斤拷校锟斤拷锟绞撅拷锟斤拷锟斤拷锟剿碉拷锟铰筹拷锟斤拷锟叫硷拷锟脚伙拷锟斤拷锟斤拷锟斤拷锟斤拷锟?
	if(pModeMenu->keyVal != 0xff)//锟叫帮拷锟斤拷锟斤拷锟斤拷
	{
		keys = pModeMenu->keyVal; //keys锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷时锟斤拷锟斤拷

		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值 keys锟斤拷锟斤拷值锟斤拷
		switch(keys)
		{
            case KEY4_CLICK_RELEASE:
                pModeMenu = &settingModeMenu1[0];
                pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
            break;
            case KEY3_CLICK_RELEASE:
                pModeMenu = &generalModeMenu[2];
                pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
            break;
            case KEY1_CLICK_RELEASE:
                v_target_l += 5;
                v_target_r += 5;
                if(v_target_l > 60) v_target_l = 60;
                if(v_target_r > 60) v_target_r = 60;
                Flag.Start_Car = 1;
            break;
            case KEY2_CLICK_RELEASE:
                v_target_l = 0;
                v_target_r = 0;
                Flag.Start_Car = 0;
            break;
		}
	}
	
}
//锟斤拷锟斤拷2锟剿碉拷锟斤拷锟斤拷锟斤拷
static void gnlMenu_Desktop2CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)//状态为刷锟斤拷时锟斤拷锟斤拷锟斤拷锟斤拷
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;//锟铰次诧拷刷锟斤拷锟剿ｏ拷刷锟斤拷一锟斤拷
		pModeMenu->keyVal = 0xFF;//锟斤拷始锟斤拷为没锟叫帮拷锟斤拷锟斤拷锟斤拷
		 
		hal_Oled_Clear();
		//display_6_8_string(110,0,"M2");

		
	}
	display_6_8_string(50,4,"TASK");
	//锟斤拷锟铰达拷锟斤拷锟斤拷锟斤拷锟斤拷说锟斤拷锟斤拷锟斤拷锟斤拷校锟斤拷锟绞撅拷锟斤拷锟斤拷锟剿碉拷锟铰筹拷锟斤拷锟叫硷拷锟脚伙拷锟斤拷锟斤拷锟斤拷锟斤拷锟?
	if(pModeMenu->keyVal != 0xff)//锟叫帮拷锟斤拷锟斤拷锟斤拷
	{
		keys = pModeMenu->keyVal; //keys锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷时锟斤拷锟斤拷

		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值 keys锟斤拷锟斤拷值锟斤拷
		switch(keys)
		{
            case KEY4_CLICK_RELEASE:
                pModeMenu = &settingModeMenu2[0];
                pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
            break;
            case KEY3_CLICK_RELEASE:
                pModeMenu = &generalModeMenu[0];
                pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
            break;
            case KEY1_CLICK_RELEASE:
            break;
		}
	}
	
}

//锟斤拷锟斤拷3锟斤拷锟狡菜碉拷锟斤拷锟斤拷锟斤拷
static void gnlMenu_Desktop3CBS(void)
{
	unsigned char keys;
	static uint8_t gray_display_state = 1;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)//状态为刷锟斤拷时锟斤拷锟斤拷锟斤拷锟斤拷
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;//锟铰次诧拷刷锟斤拷锟剿ｏ拷刷锟斤拷一锟斤拷
		pModeMenu->keyVal = 0xFF;//锟斤拷始锟斤拷为没锟叫帮拷锟斤拷锟斤拷锟斤拷
		 
		hal_Oled_Clear();
	//	display_6_8_string(110,0,"M3");

	}
	switch(gray_display_state)
	{	
		case 1:
			gray_display_state++;
			LCD_clear_L(0,1);
			display_6_8_string(0,1,"pointA:");			  //锟斤拷锟斤拷/锟斤拷   
			display_6_8_number(40,1,point_A[0]);  //smartcar_imu.left_motor_speed_cmps EncoderA
			display_6_8_number(80,1,point_A[1]); 		
	
			break;		
		case 2:
			gray_display_state++;
			LCD_clear_L(0,2);
			display_6_8_string(0,2,"pointB:");			 
			display_6_8_number(40,2,point_B[0]);  
			display_6_8_number(80,2,point_B[1]); 	
			break;
		case 3:
			gray_display_state++;
			LCD_clear_L(0,3);
			display_6_8_string(0,3,"pointC:");			 
			display_6_8_number(40,3,point_C[0]);  
			display_6_8_number(80,3,point_C[1]); 	

			break;
		case 4:
			gray_display_state++;		
			LCD_clear_L(0,4);	  
			display_6_8_string(0,4,"pointD:");			 
			display_6_8_number(40,4,point_D[0]);  
			display_6_8_number(80,4,point_D[1]); 		  
			break;
		case 5:
			gray_display_state++;
			LCD_clear_L(0,5);
//			display_6_8_string(0,5,"gray:");

			break;
		case 6:
			gray_display_state++;
			LCD_clear_L(0,6);

			break;
		case 7:
			gray_display_state++;
			LCD_clear_L(0,7);


			break;			
		default:
			gray_display_state = 1;
	}	
	//锟斤拷锟铰达拷锟斤拷锟斤拷锟斤拷锟斤拷说锟斤拷锟斤拷锟斤拷锟斤拷校锟斤拷锟绞撅拷锟斤拷锟斤拷锟剿碉拷锟铰筹拷锟斤拷锟叫硷拷锟脚伙拷锟斤拷锟斤拷锟斤拷锟斤拷锟?
	if(pModeMenu->keyVal != 0xff)//锟叫帮拷锟斤拷锟斤拷锟斤拷
	{
		keys = pModeMenu->keyVal; //keys锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷时锟斤拷锟斤拷

		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值 keys锟斤拷锟斤拷值锟斤拷
		switch(keys)
		{
            case KEY4_CLICK_RELEASE:
                pModeMenu = &settingModeMenu3[0];
                pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
            break;
            case KEY3_CLICK_RELEASE:
                pModeMenu = &generalModeMenu[1];
                pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
            break;
		}
	}
	
}

//锟斤拷锟剿碉拷1锟斤拷锟斤拷锟斤拷锟斤拷
static void stg1Menu_MainMenuCBS(void)
{
	//pMenu  MHead  MTail锟角讹拷锟斤拷锟侥结构锟斤拷指锟诫，锟斤拷锟斤拷锟剿讹拷锟斤拷锟斤拷锟斤拷源
	//static锟斤拷锟斤拷谋锟斤拷锟斤拷锟斤拷麓锟斤拷倩氐锟斤拷锟斤拷锟斤拷锟斤拷锟叫ｏ拷锟斤拷锟斤拷锟斤拷值锟斤拷锟斤拷锟斤拷一锟斤拷锟斤拷锟斤拷
	unsigned char keys;//锟斤拷值锟斤拷时锟斤拷锟斤拷谋锟斤拷锟?
	unsigned char i;//锟斤拷锟斤拷for循锟斤拷
	unsigned char ClrScreenFlag;//要锟斤拷要去刷锟斤拷锟侥憋拷志位锟斤拷锟斤拷页锟斤拷时锟斤拷刷锟斤拷锟斤拷锟斤拷锟斤拷斜锟斤拷锟斤拷锟斤拷锟斤拷示锟斤拷锟斤拷锟斤拷锟斤拷示锟斤拷锟斤拷锟斤拷页锟侥伙拷锟斤拷锟斤拷刷锟斤拷
	static stu_mode_menu *pMenu;		//锟斤拷锟斤拷锟斤拷锟芥当前选锟叫的菜碉拷
	static stu_mode_menu *bpMenu=0;		//锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷一锟轿菜碉拷选锟筋，锟斤拷要锟斤拷锟斤拷刷锟斤拷锟叫断ｏ拷锟斤拷pMenu锟斤拷= bpMenu时锟斤拷刷锟斤拷
	static unsigned char stgMainMenuSelectedPos=0;	//锟斤拷锟斤拷锟斤拷录锟斤拷前选锟叫菜碉拷锟斤拷位锟矫ｏ拷选锟斤拷锟叫憋拷锟斤拷选锟叫菜碉拷锟斤拷位锟矫ｏ拷默锟较碉拷锟斤拷1锟斤拷锟接碉拷一锟斤拷锟剿碉拷锟斤拷始
	static stu_mode_menu *MHead,*MTail;		//锟斤拷锟斤拷锟斤拷锟结构锟斤拷指锟斤拷锟斤拷为锟斤拷锟斤拷锟斤拷锟叫伙拷锟剿碉拷时锟斤拷锟斤拷页锟斤拷锟斤拷
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)	//锟斤拷要刷锟斤拷锟斤拷幕
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;	//锟铰次斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟剿拷锟斤拷耍锟街凰拷锟揭伙拷危锟斤拷锟斤拷锟斤拷屑锟斤拷锟斤拷锟斤拷锟斤拷页锟斤拷刷锟斤拷一锟斤拷
		pMenu = &settingModeMenu1[0];//执锟斤拷锟斤拷锟剿碉拷
		hal_Oled_Clear();//刷锟斤拷
		
		//display_6_8_string(10,0,pMenu->pModeType);//锟斤拷要锟斤拷示锟斤拷锟斤拷锟斤拷写锟斤拷oled锟斤拷锟芥，oled锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟绞撅拷锟揭拷锟斤拷锟斤拷锟揭伙拷锟剿拷锟?

		
	//刷锟斤拷锟酵革拷锟斤拷锟斤拷示锟斤拷时锟戒，只锟叫硷拷值锟侥憋拷锟绞憋拷锟脚斤拷锟斤拷
		
		pMenu = &settingModeMenu1[1];	//锟斤拷锟矫菜碉拷锟叫憋拷锟侥碉拷一锟斤拷选锟斤拷
		
		MHead = pMenu;			//锟斤拷录锟斤拷前锟斤拷锟矫菜碉拷锟斤拷一锟斤拷
		MTail = pMenu+6;		//锟斤拷录锟斤拷前锟斤拷锟矫菜碉拷锟斤拷锟揭伙拷锟?一页锟斤拷示4锟斤拷选锟筋，锟斤拷5锟斤拷选锟斤拷
		bpMenu = 0;	//bpMenu锟斤拷pMenu锟斤拷锟斤拷龋锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷ui锟斤拷示锟斤拷锟斤拷
 
		ClrScreenFlag = 1;	//写锟斤拷1锟斤拷使锟矫碉拷一锟轿斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟绞撅拷锟斤拷锟绞憋拷锟斤拷巡说锟斤拷斜锟斤拷锟绞撅拷锟斤拷锟斤拷锟斤拷锟斤拷锟窖★拷锟斤拷斜锟斤拷锟绞撅拷锟斤拷锟斤拷锟?
		stgMainMenuSelectedPos = 1;
		keys = 0xFF;
 
	}
	
	//锟斤拷锟斤拷锟斤拷锟斤拷锟剿碉拷 锟斤拷锟斤拷锟斤拷页锟斤拷锟斤拷
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY1_CLICK_RELEASE:		//锟斤拷
				
				if(stgMainMenuSelectedPos ==1)
				{
					MHead = MHead->pLase;
					pMenu = pMenu->pLase;
					MTail = MTail->pLase;
					stgMainMenuSelectedPos = 1;
					ClrScreenFlag = 1;
				}else
				{
					display_6_8_string(0,1*stgMainMenuSelectedPos," ");		//取锟斤拷选锟叫憋拷锟剿碉拷锟斤拷示
					pMenu = pMenu->pLase;
					stgMainMenuSelectedPos--;
				}
			break;
			case KEY2_CLICK_RELEASE:		//锟斤拷
				if(stgMainMenuSelectedPos == 7)///锟斤拷页锟斤拷选锟叫碉拷4锟斤拷锟剿碉拷锟斤拷锟铰硷拷时
				{
					MHead = MHead->pNext;	
					pMenu = pMenu->pNext;
					MTail = pMenu;
					stgMainMenuSelectedPos = 7;//stgMainMenuSelectedPos锟斤拷锟斤拷锟?
					ClrScreenFlag = 1;
				}else
				{
					display_6_8_string(0,1*stgMainMenuSelectedPos," ");		//取锟斤拷选锟叫憋拷锟剿碉拷锟斤拷示
					pMenu = pMenu->pNext;																			//锟叫伙拷锟斤拷一锟斤拷选锟斤拷
					stgMainMenuSelectedPos++;
				}

			break;
			
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			
			case KEY4_CLICK_RELEASE:	// right/OK
				pModeMenu->pChild = pMenu;
				pModeMenu = pModeMenu->pChild;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;			}
	}
	
	//锟斤拷锟铰达拷锟斤拷锟斤拷锟斤拷UI锟斤拷示锟斤拷锟斤拷示锟斤拷页锟斤拷牟说锟斤拷斜锟?
	if(bpMenu != pMenu)//锟斤拷锟街革拷锟斤拷址锟斤拷一锟铰ｏ拷锟斤拷要锟斤拷锟斤拷锟斤拷示锟斤拷锟斤拷锟斤拷锟窖撅拷强锟狡碉拷址锟斤拷一锟斤拷锟斤拷
	{
		bpMenu = pMenu;//bpMenu锟斤拷锟斤拷为锟斤拷锟节菜碉拷状态锟斤拷锟斤拷pMenu锟侥变，锟斤拷bpMenu != pMenu锟斤拷锟斤拷示锟叫帮拷锟斤拷锟斤拷锟铰ｏ拷要锟斤拷锟斤拷锟斤拷幕锟斤拷示
		if(ClrScreenFlag)//刷锟斤拷锟斤拷志位锟斤拷锟斤拷页锟斤拷时锟斤拷锟斤拷锟斤拷锟矫ｏ拷锟斤拷页锟斤拷时锟斤拷要锟斤拷锟斤拷
		{
			
			ClrScreenFlag = 0;
			pMenu = MHead;
			hal_Oled_Clear();		//锟斤拷锟斤拷 锟斤拷锟斤拷斜锟斤拷锟斤拷强锟斤拷锟斤拷锟?
			for(i=1; i<8; i++)	//锟斤拷锟斤拷一锟斤拷锟斤拷i<5锟斤拷锟斤拷为一页只锟斤拷锟斤拷示4锟斤拷锟剿碉拷锟叫憋拷
			{
				display_6_8_string(10,1*i,(char*)pMenu->pModeType);//循锟斤拷锟斤拷示锟剿碉拷锟叫憋拷锟斤拷锟斤拷锟斤拷
				pMenu = pMenu->pNext;//锟斤拷一锟斤拷
			} 
			pMenu = bpMenu;//锟斤拷pMenu指锟斤拷&settingModeMenu1[1];指锟斤拷锟揭伙拷锟斤拷说锟斤拷锟角帮拷锟絝or循锟斤拷锟斤拷pMenu = pMenu->pNext;pMenu一直锟戒化
			//锟斤拷锟铰达拷锟斤拷为锟斤拷锟斤拷锟绞撅拷锟轿伙拷锟?
			display_6_8_string(0,1*stgMainMenuSelectedPos,">");//锟斤拷色锟斤拷示
		}else//锟斤拷锟斤拷要锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷页锟斤拷时锟斤拷
		{ 
			display_6_8_string(0,1*stgMainMenuSelectedPos,">");//锟斤拷色锟斤拷示
		}	
			
				 
	}
}
//锟斤拷锟剿碉拷3锟斤拷锟斤拷锟斤拷锟斤拷
static void stg2Menu_MainMenuCBS(void)
{
	unsigned char keys;
	unsigned char i;
	unsigned char ClrScreenFlag;
	static stu_mode_menu *pMenu;
	static stu_mode_menu *bpMenu = 0;
	static unsigned char stgMainMenuSelectedPos = 0;
	static stu_mode_menu *MHead, *MTail;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		pMenu = &settingModeMenu2[0];
		hal_Oled_Clear();
		pMenu = &settingModeMenu2[1];
		MHead = pMenu;
		MTail = pMenu + 6;
		bpMenu = 0;
		ClrScreenFlag = 1;
		stgMainMenuSelectedPos = 1;
		keys = 0xFF;
	}

	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;
		switch(keys)
		{
			case KEY1_CLICK_RELEASE:
				if(stgMainMenuSelectedPos == 1)
				{
					MHead = MHead->pLase;
					pMenu = pMenu->pLase;
					MTail = MTail->pLase;
					stgMainMenuSelectedPos = 1;
					ClrScreenFlag = 1;
				}
				else
				{
					display_6_8_string(0, 1 * stgMainMenuSelectedPos, " ");
					pMenu = pMenu->pLase;
					stgMainMenuSelectedPos--;
				}
			break;

			case KEY2_CLICK_RELEASE:
				if(stgMainMenuSelectedPos == 7)
				{
					MHead = MHead->pNext;
					pMenu = pMenu->pNext;
					MTail = pMenu;
					stgMainMenuSelectedPos = 7;
					ClrScreenFlag = 1;
				}
				else
				{
					display_6_8_string(0, 1 * stgMainMenuSelectedPos, " ");
					pMenu = pMenu->pNext;
					stgMainMenuSelectedPos++;
				}
			break;

			case KEY3_CLICK_RELEASE:
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP2];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;

			case KEY4_CLICK_RELEASE:
				if(stgMainMenuSelectedPos < 5)
				{
					TaskMenu_Start(stgMainMenuSelectedPos);
				}
				else if(stgMainMenuSelectedPos == 6)
				{
					Flag_Init();
					Flag.beep_on = 1;
				}
				else if(stgMainMenuSelectedPos == 7)
				{
					Flag_Init();
					point_actual[0] = point_A[0];
					point_actual[1] = point_A[1];
					Flag.beep_on = 1;
				}
				else
				{
					pModeMenu->pChild = pMenu;
					pModeMenu = pModeMenu->pChild;
					pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
				}
			break;
		}
	}

	if(bpMenu != pMenu)
	{
		bpMenu = pMenu;
		if(ClrScreenFlag)
		{
			ClrScreenFlag = 0;
			pMenu = MHead;
			hal_Oled_Clear();
			for(i = 1; i < 8; i++)
			{
				display_6_8_string(10, 1 * i, (char*)pMenu->pModeType);
				pMenu = pMenu->pNext;
			}
			pMenu = bpMenu;
			display_6_8_string(0, 1 * stgMainMenuSelectedPos, ">");
		}
		else
		{
			display_6_8_string(0, 1 * stgMainMenuSelectedPos, ">");
		}
	}
}
static void stg3Menu_MainMenuCBS(void)
{
	//pMenu  MHead  MTail锟角讹拷锟斤拷锟侥结构锟斤拷指锟诫，锟斤拷锟斤拷锟剿讹拷锟斤拷锟斤拷锟斤拷源
	//static锟斤拷锟斤拷谋锟斤拷锟斤拷锟斤拷麓锟斤拷倩氐锟斤拷锟斤拷锟斤拷锟斤拷锟叫ｏ拷锟斤拷锟斤拷锟斤拷值锟斤拷锟斤拷锟斤拷一锟斤拷锟斤拷锟斤拷
	unsigned char keys;//锟斤拷值锟斤拷时锟斤拷锟斤拷谋锟斤拷锟?
	unsigned char i;//锟斤拷锟斤拷for循锟斤拷
	unsigned char ClrScreenFlag;//要锟斤拷要去刷锟斤拷锟侥憋拷志位锟斤拷锟斤拷页锟斤拷时锟斤拷刷锟斤拷锟斤拷锟斤拷锟斤拷斜锟斤拷锟斤拷锟斤拷锟斤拷示锟斤拷锟斤拷锟斤拷锟斤拷示锟斤拷锟斤拷锟斤拷页锟侥伙拷锟斤拷锟斤拷刷锟斤拷
	static stu_mode_menu *pMenu;		//锟斤拷锟斤拷锟斤拷锟芥当前选锟叫的菜碉拷
	static stu_mode_menu *bpMenu=0;		//锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷一锟轿菜碉拷选锟筋，锟斤拷要锟斤拷锟斤拷刷锟斤拷锟叫断ｏ拷锟斤拷pMenu锟斤拷= bpMenu时锟斤拷刷锟斤拷
	static unsigned char stgMainMenuSelectedPos=0;	//锟斤拷锟斤拷锟斤拷录锟斤拷前选锟叫菜碉拷锟斤拷位锟矫ｏ拷选锟斤拷锟叫憋拷锟斤拷选锟叫菜碉拷锟斤拷位锟矫ｏ拷默锟较碉拷锟斤拷1锟斤拷锟接碉拷一锟斤拷锟剿碉拷锟斤拷始
	static stu_mode_menu *MHead,*MTail;		//锟斤拷锟斤拷锟斤拷锟结构锟斤拷指锟斤拷锟斤拷为锟斤拷锟斤拷锟斤拷锟叫伙拷锟剿碉拷时锟斤拷锟斤拷页锟斤拷锟斤拷
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)	//锟斤拷要刷锟斤拷锟斤拷幕
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;	//锟铰次斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟剿拷锟斤拷耍锟街凰拷锟揭伙拷危锟斤拷锟斤拷锟斤拷屑锟斤拷锟斤拷锟斤拷锟斤拷页锟斤拷刷锟斤拷一锟斤拷
		pMenu = &settingModeMenu3[0];//执锟斤拷锟斤拷锟剿碉拷
		hal_Oled_Clear();//刷锟斤拷
		
		//display_6_8_string(37,0,pMenu->pModeType);//锟斤拷要锟斤拷示锟斤拷锟斤拷锟斤拷写锟斤拷oled锟斤拷锟芥，oled锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟绞撅拷锟揭拷锟斤拷锟斤拷锟揭伙拷锟剿拷锟?
		
	//刷锟斤拷锟酵革拷锟斤拷锟斤拷示锟斤拷时锟戒，只锟叫硷拷值锟侥憋拷锟绞憋拷锟脚斤拷锟斤拷
		
		pMenu = &settingModeMenu3[1];	//锟斤拷锟矫菜碉拷锟叫憋拷锟侥碉拷一锟斤拷选锟斤拷
		
		MHead = pMenu;			//锟斤拷录锟斤拷前锟斤拷锟矫菜碉拷锟斤拷一锟斤拷
		MTail = pMenu+6;		//锟斤拷录锟斤拷前锟斤拷锟矫菜碉拷锟斤拷锟揭伙拷锟?一页锟斤拷示4锟斤拷选锟筋，锟斤拷5锟斤拷选锟斤拷		锟斤拷锟斤拷锟街?锟斤拷什么锟矫ｏ拷锟斤拷
		bpMenu = 0;	//bpMenu锟斤拷pMenu锟斤拷锟斤拷龋锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷ui锟斤拷示锟斤拷锟斤拷
 
		ClrScreenFlag = 1;	//写锟斤拷1锟斤拷使锟矫碉拷一锟轿斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟绞撅拷锟斤拷锟绞憋拷锟斤拷巡说锟斤拷斜锟斤拷锟绞撅拷锟斤拷锟斤拷锟斤拷锟斤拷锟窖★拷锟斤拷斜锟斤拷锟绞撅拷锟斤拷锟斤拷锟?
		stgMainMenuSelectedPos = 1;
		keys = 0xFF;
 
	}
	
	//锟斤拷锟斤拷锟斤拷锟斤拷锟剿碉拷 锟斤拷锟斤拷锟斤拷页锟斤拷锟斤拷
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY1_CLICK_RELEASE:		//锟斤拷
				
				if(stgMainMenuSelectedPos ==1)
				{
					MHead = MHead->pLase;
					pMenu = pMenu->pLase;
					MTail = MTail->pLase;
					stgMainMenuSelectedPos = 1;
					ClrScreenFlag = 1;
				}else
				{
					display_6_8_string(0,1*stgMainMenuSelectedPos," ");		//取锟斤拷选锟叫憋拷锟剿碉拷锟斤拷示
					pMenu = pMenu->pLase;
					stgMainMenuSelectedPos--;
				}
			break;
			case KEY2_CLICK_RELEASE:		//锟斤拷
				if(stgMainMenuSelectedPos == 7)///锟斤拷页锟斤拷选锟叫碉拷4锟斤拷锟剿碉拷锟斤拷锟铰硷拷时
				{
					MHead = MHead->pNext;	
					pMenu = pMenu->pNext;
					MTail = pMenu;
					stgMainMenuSelectedPos = 7;//stgMainMenuSelectedPos锟斤拷锟斤拷锟?
					ClrScreenFlag = 1;
				}else
				{
					display_6_8_string(0,1*stgMainMenuSelectedPos," ");		//取锟斤拷选锟叫憋拷锟剿碉拷锟斤拷示
					pMenu = pMenu->pNext;																			//锟叫伙拷锟斤拷一锟斤拷选锟斤拷
					stgMainMenuSelectedPos++;
				}

			break;
			
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			
			case KEY4_CLICK_RELEASE:	// right/OK
				pModeMenu->pChild = pMenu;
				pModeMenu = pModeMenu->pChild;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;			
		}
	}
	
	//锟斤拷锟铰达拷锟斤拷锟斤拷锟斤拷UI锟斤拷示锟斤拷锟斤拷示锟斤拷页锟斤拷牟说锟斤拷斜锟?
	if(bpMenu != pMenu)//锟斤拷锟街革拷锟斤拷址锟斤拷一锟铰ｏ拷锟斤拷要锟斤拷锟斤拷锟斤拷示锟斤拷锟斤拷锟斤拷锟窖撅拷强锟狡碉拷址锟斤拷一锟斤拷锟斤拷
	{
		bpMenu = pMenu;//bpMenu锟斤拷锟斤拷为锟斤拷锟节菜碉拷状态锟斤拷锟斤拷pMenu锟侥变，锟斤拷bpMenu != pMenu锟斤拷锟斤拷示锟叫帮拷锟斤拷锟斤拷锟铰ｏ拷要锟斤拷锟斤拷锟斤拷幕锟斤拷示
		if(ClrScreenFlag)//刷锟斤拷锟斤拷志位锟斤拷锟斤拷页锟斤拷时锟斤拷锟斤拷锟斤拷锟矫ｏ拷锟斤拷页锟斤拷时锟斤拷要锟斤拷锟斤拷
		{
			
			ClrScreenFlag = 0;
			pMenu = MHead;
			hal_Oled_Clear();		//锟斤拷锟斤拷 锟斤拷锟斤拷斜锟斤拷锟斤拷强锟斤拷锟斤拷锟?
			for(i=1; i<8; i++)	//锟斤拷锟斤拷一锟斤拷锟斤拷i<5锟斤拷锟斤拷为一页只锟斤拷锟斤拷示4锟斤拷锟剿碉拷锟叫憋拷
			{
				display_6_8_string(10,1*i,(char*)pMenu->pModeType);//循锟斤拷锟斤拷示锟剿碉拷锟叫憋拷锟斤拷锟斤拷锟斤拷
				pMenu = pMenu->pNext;//锟斤拷一锟斤拷
			} 
			pMenu = bpMenu;//锟斤拷pMenu指锟斤拷&settingModeMenu1[1];指锟斤拷锟揭伙拷锟斤拷说锟斤拷锟角帮拷锟絝or循锟斤拷锟斤拷pMenu = pMenu->pNext;pMenu一直锟戒化
			//锟斤拷锟铰达拷锟斤拷为锟斤拷锟斤拷锟绞撅拷锟轿伙拷锟?
			display_6_8_string(0,1*stgMainMenuSelectedPos,">");//锟斤拷色锟斤拷示
		}else//锟斤拷锟斤拷要锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷页锟斤拷时锟斤拷
		{ 
			display_6_8_string(0,1*stgMainMenuSelectedPos,">");//锟斤拷色锟斤拷示
		}	
			
				 
	}
}

static void stg1Menu_Para1CBS(void)
{
	unsigned char keys;
	
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		//hal_Oled_ShowString(20,0,"1. Inductance",12,1);
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
		
		keys = 0xFF;
		 
	}	
	//LCD_clear_L(0,3);
	display_6_8_number(40,3,pos_out_limH); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				pos_out_limH+=5;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				pos_out_limH-=5;

			break;			
		} 
				data_test.value = pos_out_limH;
				Storage_WriteFloatNum(8*4,data_test);				

	}
}

static void stg1Menu_Para2CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,pos_out_limL); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				pos_out_limL+=5;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				pos_out_limL-=5;

			break;			
		} 
				data_test.value = pos_out_limL;
				Storage_WriteFloatNum(9*4,data_test);				

	}

}

static void stg1Menu_Para3CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,speed_adjust); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				speed_adjust+=1;
				if(speed_adjust > 50)
					speed_adjust = 50;
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				speed_adjust-=1;
				if(speed_adjust < 1)
					speed_adjust = 1;
			break;			
		} 
				data_test.value = speed_adjust;
				Storage_WriteFloatNum(10*4,data_test);				

	}
}

static void stg1Menu_Para4CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,tar_theta_limit); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				tar_theta_limit+=1;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				tar_theta_limit-=1;

			break;			
		} 
				data_test.value = tar_theta_limit;
				Storage_WriteFloatNum(11*4,data_test);				

	}

}

static void stg1Menu_Para5CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,pos_boudary); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				pos_boudary+=1;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				pos_boudary-=1;

			break;			
		} 
				data_test.value = pos_boudary;
				Storage_WriteFloatNum(12*4,data_test);				

	}
}
static void stg1Menu_Para6CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,turn_kp); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				turn_kp+=0.2;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				turn_kp-=0.2;

			break;			
		} 
				data_test.value = turn_kp;
				Storage_WriteFloatNum(13*4,data_test);				

	}
}

static void stg1Menu_Para7CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,sleep_time); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				sleep_time+=5;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				sleep_time-=5;

			break;			
		} 
				data_test.value = sleep_time;
				Storage_WriteFloatNum(14*4,data_test);				

	}	
}

static void stg1Menu_Para8CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,yaw_track_kp); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				yaw_track_kp+=0.01;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				yaw_track_kp-=0.01;

			break;	//
			case KEY1_LONG_PRESS_CONTINUOUS:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				yaw_track_kp+=0.01;
	
			break;			
			case KEY2_LONG_PRESS_CONTINUOUS:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				yaw_track_kp-=0.01;

			break;			
		} 
				data_test.value = yaw_track_kp;
				Storage_WriteFloatNum(15*4,data_test);				

	}	
}
static void stg1Menu_Para9CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);				
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,3);
	display_6_8_number(40,3,yaw_track_kd); 
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				yaw_track_kd+=0.01;
	
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				yaw_track_kd-=0.01;

			break;	//
			case KEY1_LONG_PRESS_CONTINUOUS:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				yaw_track_kd+=0.01;
	
			break;			
			case KEY2_LONG_PRESS_CONTINUOUS:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				yaw_track_kd-=0.01;

			break;			
		} 
				data_test.value = yaw_track_kd;
				Storage_WriteFloatNum(16*4,data_test);				

	}	
}
static void stg2Menu_Para1CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
		display_6_8_string(0,2,"TASK1:");
		
		keys = 0xFF;
		 
	}	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP2];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY5_CLICK_RELEASE: //锟叫硷拷锟教帮拷
//				Time0A_init(5,USER_INT0);   //锟斤拷锟斤拷确PWM时锟津，打开讹拷锟?
//				display_6_8_string(5,4,"Reset Action!");
				TaskMenu_Start(1);
			break;			
		}
	}
}

static void stg2Menu_Para2CBS(void)
{
	unsigned char keys;

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
		display_6_8_string(0,2,"TASK2:");
		
		keys = 0xFF;
		 
	}	
	LCD_clear_L(0,6);
	//display_6_8_number(60,6,Param.Send_Step); 


	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP2];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY5_CLICK_RELEASE: //锟叫硷拷锟教帮拷
				TaskMenu_Start(2);

			break;			
		}
	}
}
static void stg2Menu_Para3CBS(void)
{
	unsigned char keys;
	
	//hal_Oled_ShowString(10,38,"kp4:",8,1);
//	hal_Oled_ShowNum(38, 38, kp4, 2,8,1);
//	hal_Oled_Refresh();
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
		display_6_8_string(0,2,"stg2Para3:");

		keys = 0xFF;
		 
	}	

	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP2];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
//				kp4++;
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
//				kp4--;
			break;
			case KEY5_CLICK_RELEASE: //锟叫硷拷锟教帮拷
				//display_6_8_string(5,4,"TASK2 Action!");
				TaskMenu_Start(3);
			break;				
			
		}
	}		
}
static void stg2Menu_Para4CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,0,(char*)pModeMenu->pModeType);
		display_6_8_string(0,28,"stg2Para4:");
				 
	}		
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
//			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
//				kp2++;
//			break;			
//			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
//				kp2--;
//			break;
			case KEY5_CLICK_RELEASE: //锟叫硷拷锟教帮拷
				//display_6_8_string(5,4,"TASK2 Action!");
				TaskMenu_Start(4);
			break;				
		}
	}		

}
static void stg2Menu_Para5CBS(void)
{
	
	static char key_value ;
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
		//display_6_8_string(0,2,"stg2Para5:");
				 
	}	
	Flag.Start_Car = 0;
	
			display_6_8_string(0,2,"A:");			  //锟斤拷锟斤拷/锟斤拷   
			display_6_8_number(40,2,point_A[0]);  //smartcar_imu.left_motor_speed_cmps EncoderA
			display_6_8_number(80,2,point_A[1]); 		

			display_6_8_string(0,3,"B:");			 
			display_6_8_number(40,3,point_B[0]);  
			display_6_8_number(80,3,point_B[1]); 	

			display_6_8_string(0,4,"C:");			 
			display_6_8_number(40,4,point_C[0]);  
			display_6_8_number(80,4,point_C[1]); 	
 
			display_6_8_string(0,5,"D:");			 
			display_6_8_number(40,5,point_D[0]);  
			display_6_8_number(80,5,point_D[1]); 		  

			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); //		
			
	display_6_8_number(80,6,Flag.Start_Car);
	switch(key_value)
	{
		case 0:
			display_6_8_string(50,6,"!A!");		
		break;
		case 1:
			display_6_8_string(50,6,"!C!");		
		break;		
		case 2:
			display_6_8_string(50,6,"!B!");		
		break;			
		case 3:
			display_6_8_string(50,6,"!D!");		
		break;			
		
	}
	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				if(key_value < 3)
				key_value++;
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				if(key_value > 0)
					key_value--;
			break;
//			case KEY4_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
//				point_C[0] = point_actual[0];
//				point_C[1] = point_actual[1];
//			break;			
			case KEY5_CLICK_RELEASE:		//锟叫硷拷 锟斤拷小锟斤拷锟斤拷值

			switch(key_value)
			{
				case 0:
				point_A[0] = point_actual[0];
				point_A[1] = point_actual[1];			

				data_test.value = point_actual[0];
				Storage_WriteFloatNum(0*4,data_test);		
					data_test.value = point_actual[1];
				Storage_WriteFloatNum(1*4,data_test);			
					break;
				case 2:
				point_B[0] = point_actual[0];
				point_B[1] = point_actual[1];	
				
				data_test.value = point_actual[0];
				Storage_WriteFloatNum(2*4,data_test);		
				data_test.value = point_actual[1];
				Storage_WriteFloatNum(3*4,data_test);					
					break;		
				case 1:
				point_C[0] = point_actual[0];
				point_C[1] = point_actual[1];			
				data_test.value = point_actual[0];
				Storage_WriteFloatNum(4*4,data_test);		
				data_test.value = point_actual[1];
				Storage_WriteFloatNum(5*4,data_test);					
					break;			
				case 3:
				point_D[0] = point_actual[0];
				point_D[1] = point_actual[1];
				data_test.value = point_actual[0];				
				Storage_WriteFloatNum(6*4,data_test);		
				data_test.value = point_actual[1];
				Storage_WriteFloatNum(7*4,data_test);					
					break;	
				default:
					break;
			}
				key_value++;
			  key_value %= 4;
//				point_D[0] = point_actual[0];
//				point_D[1] = point_actual[1];
//				data_test.value = point_actual[0];
//				Storage_WriteFloatNum(0,data_test);		
			
			break;	
			
		}
	}	
}
static void stg2Menu_Para6CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,0,(char*)pModeMenu->pModeType);
		display_6_8_string(0,28,"stg2Para6:");
				 
	}		
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
//			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
//				kp2++;
//			break;			
//			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
//				kp2--;
//			break;
			case KEY5_CLICK_RELEASE: //锟叫硷拷锟教帮拷
				//display_6_8_string(5,4,"TASK2 Action!");

			break;				
		}
	}		

}
static void stg2Menu_Para7CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,0,(char*)pModeMenu->pModeType);
		display_6_8_string(0,28,"stg2Para6:");
				 
	}		
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP1];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
//			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
//				kp2++;
//			break;			
//			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
//				kp2--;
//			break;
			case KEY5_CLICK_RELEASE: //锟叫硷拷锟教帮拷
				//display_6_8_string(5,4,"TASK2 Action!");

			break;				
		}
	}		

}

static void stg3Menu_Para1CBS(void)
{
	unsigned char keys;
	
	//hal_Oled_ShowString(10,38,"kp2:",8,1);
	//hal_Oled_ShowNum(38, 38, kp2, 2,8,1);

	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
				
		keys = 0xFF;

	}	

			display_6_8_number(40,2,point_A[0]);  //smartcar_imu.left_motor_speed_cmps EncoderA
//			display_6_8_number(80,1,point_A[1]); 		

//			display_6_8_string(0,2,"B:");			 
//			display_6_8_number(40,2,point_B[0]);  
//			display_6_8_number(80,2,point_B[1]); 	

//			display_6_8_string(0,3,"C:");			 
//			display_6_8_number(40,3,point_C[0]);  
//			display_6_8_number(80,3,point_C[1]); 	
// 
//			display_6_8_string(0,4,"D:");			 
//			display_6_8_number(40,4,point_D[0]);  
//			display_6_8_number(80,4,point_D[1]); 		  

		//point_actual[1]
			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); 	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				point_A[0] += 1;
//				point_A[1] = point_actual[1];
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				point_A[0] -= 1;
//				point_B[0] = point_actual[0];
//				point_B[1] = point_actual[1];
			break;
//			case KEY4_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
//				point_C[0] = point_actual[0];
//				point_C[1] = point_actual[1];
//			break;			
//			case KEY5_CLICK_RELEASE:		//锟叫硷拷 锟斤拷小锟斤拷锟斤拷值
//				point_D[0] = point_actual[0];
//				point_D[1] = point_actual[1];
////				data_test.value = point_actual[0];
////				Storage_WriteFloatNum(0,data_test);		
//			
//			break;			
			
		}
				data_test.value = point_A[0];
				Storage_WriteFloatNum(0*4,data_test);	
	}
}


static void stg3Menu_Para2CBS(void)
{
	unsigned char keys;
	
	//hal_Oled_ShowString(10,38,"kp3:",8,1);
//	hal_Oled_ShowNum(38, 38, kp3, 2,8,1);
//	hal_Oled_Refresh();
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);		
		
		keys = 0xFF;
		 
	}	
//			display_6_8_string(0,2,"A:");			  //锟斤拷锟斤拷/锟斤拷   
			display_6_8_number(40,2,point_A[1]);  //smartcar_imu.left_motor_speed_cmps EncoderA
//			display_6_8_number(80,1,point_A[1]); 		

//			display_6_8_string(0,2,"B:");			 
//			display_6_8_number(40,2,point_B[0]);  
//			display_6_8_number(80,2,point_B[1]); 	

//			display_6_8_string(0,3,"C:");			 
//			display_6_8_number(40,3,point_C[0]);  
//			display_6_8_number(80,3,point_C[1]); 	
// 
//			display_6_8_string(0,4,"D:");			 
//			display_6_8_number(40,4,point_D[0]);  
//			display_6_8_number(80,4,point_D[1]); 		  

		//point_actual[1]
			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); 
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				point_A[1] += 1;
//				point_A[1] = point_actual[1];
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				point_A[1] -= 1;
//				point_B[0] = point_actual[0];
//				point_B[1] = point_actual[1];
			break;
		
		}
				data_test.value = point_A[1];
				Storage_WriteFloatNum(1*4,data_test);	
	}	
}

static void stg3Menu_Para3CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);		
		
		keys = 0xFF;
		 
	}		
			display_6_8_number(40,2,point_B[0]);  //smartcar_imu.left_motor_speed_cmps EncoderA
//			display_6_8_number(80,1,point_A[1]); 		

//			display_6_8_string(0,2,"B:");			 
//			display_6_8_number(40,2,point_B[0]);  
//			display_6_8_number(80,2,point_B[1]); 	

//			display_6_8_string(0,3,"C:");			 
//			display_6_8_number(40,3,point_C[0]);  
//			display_6_8_number(80,3,point_C[1]); 	
// 
//			display_6_8_string(0,4,"D:");			 
//			display_6_8_number(40,4,point_D[0]);  
//			display_6_8_number(80,4,point_D[1]); 		  

		//point_actual[1]
			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); 
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				point_B[0] += 1;
//				point_A[1] = point_actual[1];
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				point_B[0] -= 1;
//				point_B[0] = point_actual[0];
//				point_B[1] = point_actual[1];
			break;
		
		}
				data_test.value = point_B[0];
				Storage_WriteFloatNum(2*4,data_test);			
	}	
}

static void stg3Menu_Para4CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
//		display_6_8_string(0,2,"stg3Para4:");
				 
	}		
			display_6_8_number(40,2,point_B[1]);  //smartcar_imu.left_motor_speed_cmps EncoderA
//			display_6_8_number(80,1,point_A[1]); 		

//			display_6_8_string(0,2,"B:");			 
//			display_6_8_number(40,2,point_B[0]);  
//			display_6_8_number(80,2,point_B[1]); 	

//			display_6_8_string(0,3,"C:");			 
//			display_6_8_number(40,3,point_C[0]);  
//			display_6_8_number(80,3,point_C[1]); 	
// 
//			display_6_8_string(0,4,"D:");			 
//			display_6_8_number(40,4,point_D[0]);  
//			display_6_8_number(80,4,point_D[1]); 		  

		//point_actual[1]
			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); 
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				point_B[1] += 1;
//				point_A[1] = point_actual[1];
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				point_B[1] -= 1;
//				point_B[0] = point_actual[0];
//				point_B[1] = point_actual[1];
			break;
		
		}
				data_test.value = point_B[1];
				Storage_WriteFloatNum(3*4,data_test);			
	}

}

static void stg3Menu_Para5CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
//		display_6_8_string(0,2,"stg3Para5:");
				 
	}	
			display_6_8_number(40,2,point_C[0]);  //smartcar_imu.left_motor_speed_cmps EncoderA
//			display_6_8_number(80,1,point_A[1]); 		

//			display_6_8_string(0,2,"B:");			 
//			display_6_8_number(40,2,point_B[0]);  
//			display_6_8_number(80,2,point_B[1]); 	

//			display_6_8_string(0,3,"C:");			 
//			display_6_8_number(40,3,point_C[0]);  
//			display_6_8_number(80,3,point_C[1]); 	
// 
//			display_6_8_string(0,4,"D:");			 
//			display_6_8_number(40,4,point_D[0]);  
//			display_6_8_number(80,4,point_D[1]); 		  

		//point_actual[1]
			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); 	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				point_C[0] += 1;
//				point_A[1] = point_actual[1];
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				point_C[0] -= 1;
//				point_B[0] = point_actual[0];
//				point_B[1] = point_actual[1];
			break;
		}
				data_test.value = point_C[0];
				Storage_WriteFloatNum(4*4,data_test);			
	}
}
static void stg3Menu_Para6CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
				 
	}	
			display_6_8_number(40,2,point_C[1]);  //smartcar_imu.left_motor_speed_cmps EncoderA
//			display_6_8_number(80,1,point_A[1]); 		

//			display_6_8_string(0,2,"B:");			 
//			display_6_8_number(40,2,point_B[0]);  
//			display_6_8_number(80,2,point_B[1]); 	

//			display_6_8_string(0,3,"C:");			 
//			display_6_8_number(40,3,point_C[0]);  
//			display_6_8_number(80,3,point_C[1]); 	
// 
//			display_6_8_string(0,4,"D:");			 
//			display_6_8_number(40,4,point_D[0]);  
//			display_6_8_number(80,4,point_D[1]); 		  

		//point_actual[1]
			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); 	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				point_C[1] += 1;
//				point_A[1] = point_actual[1];
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				point_C[1] -= 1;
//				point_B[0] = point_actual[0];
//				point_B[1] = point_actual[1];
			break;
		}
				data_test.value = point_C[1];
				Storage_WriteFloatNum(5*4,data_test);			
	}
}
static void stg3Menu_Para7CBS(void)
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();	//锟斤拷锟斤拷
		
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
//		display_6_8_string(0,2,"stg3Para5:");
				 
	}	
			display_6_8_number(40,2,point_D[0]);  //smartcar_imu.left_motor_speed_cmps EncoderA
//			display_6_8_number(80,1,point_A[1]); 		

//			display_6_8_string(0,2,"B:");			 
//			display_6_8_number(40,2,point_B[0]);  
//			display_6_8_number(80,2,point_B[1]); 	

//			display_6_8_string(0,3,"C:");			 
//			display_6_8_number(40,3,point_C[0]);  
//			display_6_8_number(80,3,point_C[1]); 	
// 
//			display_6_8_string(0,4,"D:");			 
//			display_6_8_number(40,4,point_D[0]);  
//			display_6_8_number(80,4,point_D[1]); 		  

		//point_actual[1]
			display_6_8_number(40,7,point_actual[0]);  
			display_6_8_number(80,7,point_actual[1]); 	
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;	//锟街革拷锟剿碉拷锟斤拷锟斤拷值
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:	//锟斤拷锟?取锟斤拷
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE:		//锟斤拷锟?锟斤拷锟斤拷锟斤拷锟斤拷
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:		//锟较硷拷 锟斤拷锟斤拷锟斤拷锟街?
				point_D[0] += 1;
//				point_A[1] = point_actual[1];
			break;			
			case KEY2_CLICK_RELEASE:		//锟铰硷拷 锟斤拷小锟斤拷锟斤拷值
				point_D[0] -= 1;
//				point_B[0] = point_actual[0];
//				point_B[1] = point_actual[1];
			break;
		}
				data_test.value = point_D[0];
				Storage_WriteFloatNum(6*4,data_test);			
	}
}

static void stg3Menu_Para8CBS(void)   /* 8. D_y -> point_D[1], storage index 7 */
{
	unsigned char keys;
	if(pModeMenu->refreshScreenCmd == SCREEN_CMD_RESET)
	{
		pModeMenu->refreshScreenCmd = SCREEN_CMD_NULL;
		hal_Oled_Clear();
		display_6_8_string(0,1,(char*)pModeMenu->pModeType);
	}
			display_6_8_number(40,2,point_D[1]);
			display_6_8_number(40,7,point_actual[0]);
			display_6_8_number(80,7,point_actual[1]);
	if(pModeMenu->keyVal != 0xff)
	{
		keys = pModeMenu->keyVal;
		pModeMenu->keyVal = 0xFF;
		switch(keys)
		{
			case KEY3_CLICK_RELEASE:      /* left: cancel/back to parent */
				pModeMenu = pModeMenu->pParent;
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY3_LONG_PRESS_RELEASE: /* left long: back to desktop3 */
				pModeMenu = &generalModeMenu[GNL_MENU_DESKTOP3];
				pModeMenu->refreshScreenCmd = SCREEN_CMD_RESET;
			break;
			case KEY1_CLICK_RELEASE:      /* up: D_y + 1 */
				point_D[1] += 1;
			break;
			case KEY2_CLICK_RELEASE:      /* down: D_y - 1 */
				point_D[1] -= 1;
			break;
		}
				data_test.value = point_D[1];
				Storage_WriteFloatNum(7*4,data_test);
	}
}

/* [restored] key-event callback: store key into current menu node (registered by hal_KeyProc) */
static void KeyEventHandle(KEY_VALUE_TYPEDEF keys)
{
	pModeMenu->keyVal = keys;
}

/* [restored] app main task (OS_TASK2): run current menu node action periodically */
void AppProc(void)
{
	pModeMenu->action();
}
