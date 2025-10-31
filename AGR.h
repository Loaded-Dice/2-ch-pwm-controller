
#define SIZE(A) sizeof(A) / sizeof(A[0])
#define ABSDELTA(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define IN_RANGE2(x, a, b) (((x) >= (MIN(a, b))) && ((x) <= (MAX(a, b)))) // order of a b doesnt matter
#define IN_RANGE(x, low, high) (((x) >= (MIN(a, b))) && ((x) <= (high)))
#define IN_RANGE64(x, c) (((x) >= (c - (c >> 6))) && ((x) <= (c + (c >> 6))))  //+- 1,56%  is  x in range of , (c+-n%)
#define IN_RANGE32(x, c) (((x) >= (c - (c >> 5))) && ((x) <= (c + (c >> 5))))  //+- 3,135% is  x in range of , (c+-n%)
#define IN_RANGE16(x, c) (((x) >= (c - (c >> 4))) && ((x) <= (c + (c >> 4))))  //+- 6,25%  is  x in range of , (c+-n%)
#define IN_RANGE8(x, c) (((x) >= (c - (c >> 3))) && ((x) <= (c + (c >> 3))))   //+- 12,5%  is  x in range of , (c+-n%)
#define IN_RANGE4(x, c) (((x) >= (c - (c >> 2))) && ((x) <= (c + (c >> 2))))   //+- 25%    is  x in range of , (c+-n%)
#define CLAMP(x, low, high) (((x) > (high)) ? (high) : (((x) < (low)) ? (low) : (x)))
#define CLAMP2(x, a, b) (((x) > (MAX(a, b))) ? (MAX(a, b)) : (((x) < (MIN(a, b))) ? (MIN(a, b)) : (x))) // order of a b doesnt matter
#define MASK_N_BITS(n) ((uint64_t(1) << (n)) - 1)
#define START_AT_12_OCLOCK(a) a-90
#define CH1IDX 0
#define CH2IDX 1

// Pinout for NodeMCU 32S
#define V_CURR_CH1_PIN 36 // SVP
#define V_CURR_CH2_PIN 39 // SVN
#define FB_SIG_CH1_PIN 34 // 
#define FB_SIG_CH2_PIN 35 // 
#define ENC_A_PIN      25 // 
#define ENC_B_PIN      33 // 
#define ENC_BTN_PIN    26 // 
#define V_SYS_PIN      32 // 
#define PWM_CH1_A_PIN  16 // 
#define PWM_CH1_B_PIN  17 // 
#define PWM_CH2_A_PIN  18 // 
#define PWM_CH2_B_PIN  19 // 
#define WS2812B_PIN    27 // 
#define PWM_FAN_PIN    4  // 
#define INT_I2C_PIN    23 // 
#define DISPLAY_RST    15 // boot strapping low on boot


#define PWM_AGR_FREQ 1000
#define PWM_AGR_DEPTH 12
#define PWM_FAN_FREQ 5000
#define PWM_FAN_DEPTH 8
#include <Arduino.h>
#include <Wire.h>
//#include <FastLED_WaveForms.h>

// #include "soc/gpio_struct.h"
// #include "soc/gpio_reg.h"
// #include "driver/gpio.h"
#include "PCF8575.h"
PCF8575 PCF(0x20);
enum ioAlias {IO_EN_5V, IO_EN_PWM};


#include <driver/pulse_cnt.h> //#include <driver/pcnt.h>

#include <TimeLib.h>
#include <DS1307RTC.h>
#include "FastLED_timers.h"

#include <U8g2lib.h>
//#define U8X8_HAVE_HW_I2C
#include "img.h"
// Use  SW_I2C --> to ignore NACK Errors in communication
U8G2_SSD1309_128X64_NONAME0_F_SW_I2C u8g2(U8G2_R0, 22, 21,DISPLAY_RST);  // SW_I2C Pin order scl sda rst
//U8G2_SSD1309_128X64_NONAME0_F_HW_I2C u8g2(U8G2_R0,DISPLAY_RST, 22, 21);  // HW_I2C Pin order rst scl sda 
//U8G2_SSD1309_128X64_NONAME0_F_HW_I2C u8g2(U8G2_R0, DISPLAY_RST); 

#include <nvs_flash.h>
#include <Preferences.h>
Preferences pref;
  void switchDisp(); 
  void saveData();
  void resetData();

  #define SHOW_LOGO true
  
  int16_t contrast = 127;

char date[20];
char buff[200];

uint16_t buff_V[4][500];
uint16_t buffRMS_A[4][500];
uint16_t buffPWM[4][500];

int8_t fan_pwm_p = 0;

volatile bool  encBtnFlag = false;
long encRotVal = 0;


struct encObj {    // add long debounce
  const int pinA = ENC_A_PIN;
  const int pinB = ENC_B_PIN;
  const int pinBtn = ENC_BTN_PIN;
   pcnt_unit_handle_t pcnt_unit = NULL; //constexpr
  long val = 0;
  long valLast = 0;
  bool rotFlag = false;
  bool btnFlag = false;
  long delta = 0;
  };
encObj enc;

//-------------------------------------===================={ADC Current}====================-------------------------------------//
#define TEST_CYCLES 140000UL

enum movePhases{MP_OPEN, MP_SUSTAIN, MP_CLOSE, MP_DELAY};
enum testModes{MOVE_SIG, MOVE_TMDC, MOVE_MANUAL };
enum errorTypes{ERR_NONE, ERR_FAULT5V, ERR_SIG_UNPLAUSIBLE, ERR_CURRENT, ERR_PWM_EXCEEDED, ERR_MOVEPHASE_STUCK, ERR_VSYS, ERR_VALVE_STUCK };
enum status{STATE_INACTIVE,STATE_RUNNING,STATE_FINISHED,STATE_ERROR};

struct channel {

  struct pins_t{
    int pwmA =-1 ;
    int pwmB = -1;
    int sig = -1;
    int current = -1;
  } pins;
// Pin states IO exp  
  bool enablePWM = false;
  bool enable5v = false;
  bool fault5v = false;
  uint8_t error = ERR_NONE;
  uint8_t status = STATE_INACTIVE;
//process var
  bool swapAB = false;
  uint16_t pwmFreq = PWM_AGR_FREQ; // usually 1000Hz

  uint16_t stepSize_ms = 5; // round about 5ms
  uint16_t p2p_mA = 0;
  uint16_t rms_mA = 0; // rms current in [mA], live updated value  (updated externally) 
  uint16_t signal_mV = 0; //  live updated value  (updated externally) 
  bool enduranceEn = false; // endurance test active state  (set by user)
  time_t unixTimeStart = 0; //will be set by external function
  int8_t testMode = MOVE_MANUAL;  //MOVE_SIG,MOVE_TMDC (SIG is Signal controlled, TMDC is Time & DutyCycle controlled) (set by user)
  int16_t dcMin = 0;      //dutycyle min (mostly = 0) (possible range -2^12 to 2^12)
  int16_t dcMax = 0;      //dutycyle max
  uint16_t sigMin = 1200;  //[mV] 0 to 5000 = 0 to 5V
  uint16_t sigMax = 3500;  //[mV] 0 to 5000 = 0 to 5V rise pwm until reached
  uint16_t currentStop = 2000; //max rms current in [mA] 
  int16_t dutyCycle = 0;  //save  duty cyle here (possible range -2^12 to 2^12)
  int16_t step_dc_open = 25; // duty cycle change per stepSize_ms
  int16_t step_dc_close = 25; // duty cycle change per stepSize_ms
  //stepSize_dc = 25 --> after 500 ms @ 5ms per call -> duty ~= 2500 --> 61%
  // timing variables set by user
  uint16_t cycle_ms = 2000;  // round about 2000 ms / cycle --> 400 process steps / cycle @ stepSize_ms = 5
  uint16_t open_ms = 500;    // time to spend while ramping PWM
  uint16_t sustain_ms = 500; // time that the PWM should be held after opening
  uint16_t close_ms = 0;  // when close_ms = 0, pwm will be set to dcMin after MP_SUSTAIN is done otherwise reduce gradually

//--------------------------------------------------
// the below values are for you to change and keep track
  //stepSize_dc will be evaluated (estimated) by external funtion to achive opening within open_ms (+/-10%)
  uint64_t stepTimer = 0; // if millis()>stepSize_ms ->change pwm & evaluate, then set to millis() + stepSize_ms
  uint64_t stepCount = 0; // when > TEST_CYCLES = test finished (will be checked in  chkStop(channel * channel))
  //when !enduranceEn dutyCycle can be set directly by user otherwise the variable is used to save current duty cycle
  uint8_t movePhase = MP_OPEN; //MP_OPEN --> MP_SUSTAIN --> MP_CLOSE --> MP_DELAY
  uint64_t mpTimer_ms = 0;  // movePhase timer. set to millis() on new movePhase

  // process variables measurements & calculation
  uint16_t open_meas = 0; //when testMode == MOVE_TMDC --> open_meas = open_ms 
  uint16_t close_meas = 0; //when testMode == MOVE_TMDC --> close_meas = close_ms 
  uint16_t delay_ms = 0;
  // when open_meas + sustain_ms + close_meas > cycle_ms set delay_ms to 0
  // otherwise calculate by cycle_ms - open_meas - sustain_ms - close_meas
  
};
channel ch[2];


//-------------------------------------===================={OLED Interface}====================-------------------------------------//

enum displayMode{DISP_OFF, DISP_LOGO, DISP_DASH, DISP_MENU, DISP_VALADJ, DISP_CH1, DISP_CH2, DISP_PREF, DISP_SETTIME, DISP_MSG};
uint8_t disp = DISP_OFF;
uint8_t dispLast = DISP_OFF;

struct oled_t {
  uint8_t disp = DISP_LOGO;
  uint8_t dispLast = DISP_OFF;
  int refresh_ms = 50;
  uint64_t switchTimer = 0;
  uint64_t refreshTimer = 0;
};
oled_t oled;
enum fontSel{TXT_5_8,VALADJ_14_14,ARROW_8_8,TITLE_7_13};

  uint8_t fontW;
  uint8_t fontH;
  uint8_t font_w = 14;
  uint8_t fontSpace = 1;
  //char icon values
  #define VALADJ_OK 47
  #define VALADJ_BACK 85
  #define VALADJ_POS 109
  #define VALADJ_UPDOWN 77
  #define VALADJ_UP  123
  #define VALADJ_DOWN  125
  #define VALADJ_LEFT  44
  #define VALADJ_RIGHT  46 
  #define VALADJ_ERROR  33 
  #define SUBM_ARROW 78
  
  typedef struct{ 
    int32_t min; 
    int32_t  max; 
    int32_t val;  
    int32_t val_bak;  
    int32_t step; 
    String  descVal; // descriptive text pointer
    String  descBounds; // descriptive text pointer
    String  valStr; // hold the number as String 
    int8_t editPos; // edit val pos // -1 = back , 0 = fist number .... valStr.length() = ok
    bool editMode;
    bool doneFlag;
    uint8_t valDest;
  } valAjdType;
valAjdType valAdj;
  
#define M_TXT_LEN  20
  enum val_type { REF_NONE, REF_U8,  REF_I8, REF_U16,  REF_I16, REF_INT, REF_I32, REF_U32, REF_BOOL, REF_CHAR, REF_STR, REF_LONG, REF_UL, REF_CSTR, REF_INDIRCONF,REF_OUTCONF}; //REF_IN_CFG
  enum ret_type { RET_NONE, RET_NUM32, RET_BAR, RET_PERCENT, RET_STR, RET_I100F };

  struct m_item {
    const char text[M_TXT_LEN];
    void* valueref;
    const uint8_t valtype;
    const uint8_t returntype;  
    const unsigned char* iconBmp;
    const uint8_t parentDisp;
    const uint8_t childDisp;
    void (*callback)();
  };
  
  bool none;

  m_item itemList[] = {
    /*
    // text           wert ptr   , valtype , returntype,      *iconBmp,                 thisDisp,  childDisp    onclickcallback

    status
    {"5V An",    &dirList[IN_RIGHT], REF_INDIRCONF,  RET_NONE,     in_right_19x19,           DISP_MENU,  DISP_CFG_INDIR, switchDisp}, 
    {"Sig[V]",      &dirList[IN_UP],    REF_INDIRCONF,  RET_NONE,     in_up_19x19,              DISP_MENU,  DISP_CFG_INDIR, switchDisp}, 
    {"PWM",    &dirList[IN_DOWN],  REF_INDIRCONF,  RET_NONE,     in_down_19x19,            DISP_MENU,  DISP_CFG_INDIR, switchDisp}, 
    {"Strom",  &dirList[IN_PULL],  REF_INDIRCONF,  RET_NONE,     in_pull_19x19,            DISP_MENU,  DISP_CFG_INDIR, switchDisp}, 
    Dauerlauf
    {"Zyklen",          &contrast,          REF_I16,        RET_BAR,      menu_contrast_19x19,      DISP_MENU,  DISP_CONTR,   switchDisp}, // drar arc bar around icon?
    {"Zeit",     &dirList[IN_LEFT],  REF_INDIRCONF,  RET_NONE,     in_left_19x19,            DISP_MENU,  DISP_CFG_INDIR, switchDisp}, 

    {"Cfg Hebel drücken", &dirList[IN_PUSH],  REF_INDIRCONF,  RET_NONE,     in_push_19x19,            DISP_MENU,  DISP_CFG_INDIR, switchDisp}, 
    // {"Cfg Beschleunigen", &outSpeed,          REF_OUTCONF,    
    // {"Cfg Bremsen",       &outBreak,          REF_OUTCONF,      
    // {"Cfg Lenk. links",   &outLeft,           REF_OUTCONF,      
    // {"Cgf Lenk. rechts",  &outRight,          REF_OUTCONF,    
        {"Zurück",            &none,              REF_NONE,       RET_NONE,     exit_home_19x19,          DISP_MENU,  DISP_MAIN,    switchDisp},
    {"Speichern",         &none,              REF_NONE,       RET_NONE,     menu_save_19x19,          DISP_MENU,  DISP_MENU,    saveData},
    {"Laden",             &none,              REF_NONE,       RET_NONE,     menu_restore_19x19,       DISP_MENU,  DISP_MENU,    resetData},
    {"Config Outp.",  &none,       REF_NONE,    RET_NONE,     menu_output_conf_19x19,   DISP_MENU,  DISP_CFG_OUT, switchDisp}
    */
  };

  int menuDestVal = 0;
  int currentItem = 0;
  bool rtcFound = false;
  bool timeIsSet = false;
  tmElements_t tm;

//-------------------------------------===================={ADC Current}====================-------------------------------------//

#define ADC_BUFF_SIZE 512       // Ringbuffer size (512 samples per channel)

typedef struct{
  int read_n_samples = 100;
  int average_n_readings = 3; // aka CONVERSIONS_PER_PIN - for averaging pro:reduced noise; con:less accurate (try between 1 and 8)
  int sample_rate = 20000;
  int icOffset[2] = {2047,2047}; // make measurement on startup when pwm is off
}adcPref;

adcPref adc;

// ADC pins array (only ADC1 pins supported)
uint8_t adc_pins[] = {V_CURR_CH1_PIN, V_CURR_CH2_PIN};
uint8_t adc_pins_count = sizeof(adc_pins) / sizeof(uint8_t);

// Ringbuffer structure for each channel
typedef struct {
  uint16_t buffer[ADC_BUFF_SIZE]; // 12-bit ADC values
  volatile uint16_t write_idx;  // Write index
  volatile uint16_t read_idx;   // Read index
  volatile bool is_running;     // Sampling state
  TaskHandle_t task_handle;     // FreeRTOS task handle
} ChannelBuffer;

// Buffers for each channel
ChannelBuffer ch1_buffer = { .write_idx = 0, .read_idx = 0, .is_running = false };
ChannelBuffer ch2_buffer = { .write_idx = 0, .read_idx = 0, .is_running = false };




