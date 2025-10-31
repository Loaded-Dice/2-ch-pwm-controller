#include "AGR.h"
/*
logic

on start
check for failsave data 
 - if failsave found: ask to load
check rtc

SSD1309 :
  I2C
    BS1 = 1
    BS2 = 0
    Pinout
      1  Vss   Gnd
      2  Vdd   3V3
      4  A0    Gnd
      7  D0    SCL(22)
      8  D1    SDA(21) Combined
      9  D2    SDA(21) Combined
      16 Rst   ?EN? 5?

  SPI:
    BS1 = 0
    BS2 = 0
    Pinout
      1  Vss   Gnd
      2  Vdd   3V3
      4  A0    9
      7  D0    SCK
      8  D1    MOSI
      15 D2    CS
      16 Rst   8

*/

// GPIO21 = SDA (A4)
// GPIO22 = SCL (A5)

// DS1307-RTC
// IO EXPANDER - PCF8575TS/1,112 Out 5V
// P00 Enable PWM ch1 // out
// P01 Fault  5V  ch1 // IN
// P02 Enable 5V  ch1 // out
// P17 Enable PWM ch2 // out
// P16 Enable 5V  ch2 // out
// P15 Fault  5V  ch2 // IN


  //external stop condion evaluation
  // void chkStop(channel * channel){}
  // call this after each iteration
  // and act according to changed variables


/*
Dahboard ( update when endurance test active)
half screen / ch

status (running stopped error)
dutycycle
5V on / off
cycles done
signal (as slider) 0 to 5V
rms current
run time
remain time = (runtime/cycles done) * (TEST_CYCLES - cycles done)
DISP_CHX


TO DO:
implement pref as savepoint
watchdog vSYS
meas initial max rms current @ 100% 
meas initial rms current @ PWM 0 to 100% (100 samples)
meas initial signal V @ PWM 0 to 100% (100 samples)
evaluation vSig --> deviation lin reg
evaluation current rms 
evaluation current p2p

*/

volatile bool adc_conversion_done = false;// Flag for ADC conversion done
void ARDUINO_ISR_ATTR adcComplete() { adc_conversion_done = true; }// ISR function for ADC completion

volatile bool ioflag = false;
void pcf_irq(){ ioflag = true;} // ISR function for IO Expander interrupt

void encBtn_irq(){enc.btnFlag = true;}

void setup() {
  // RST-Pin initialisieren
  pinMode(DISPLAY_RST, OUTPUT);
  digitalWrite(DISPLAY_RST, LOW); // keep boot strapping pin low during boot
  delay(1000); // Warte kurz nach dem Booten
  Serial.begin(115200);
  // Reset-Sequenz für SSD1309
  digitalWrite(DISPLAY_RST, HIGH); // RST auf HIGH (Display aktiv)
  delay(50); // Warte auf Stabilisierung
  digitalWrite(DISPLAY_RST, LOW);  // Reset-Puls (LOW für 10 ms)
  delay(10); // gemäß SSD1309-Datasheet
  digitalWrite(DISPLAY_RST, HIGH); // Zurück auf HIGH
  delay(50); // Warte auf Display-Initialisierung

  Wire.begin();
  IO_setup();
  // Wire.setClock(400000L);
  setup_ch();
  Serial.println("0");delay(500);
  rtc_setup();
  Serial.println("1");delay(500);
  oled_setup();
  Serial.println("2");delay(500);
  encoder_setup();
  Serial.println("3");delay(500);
  
  setupPWM();
  Serial.println("4");delay(500);
  adc_setup();

}



void setup_ch(){

    ch[0].pins.pwmA     = PWM_CH1_A_PIN;
    ch[0].pins.pwmB     = PWM_CH1_B_PIN;
    ch[0].pins.sig      = FB_SIG_CH1_PIN;
    ch[0].pins.current  = V_CURR_CH1_PIN;

    ch[1].pins.pwmA     = PWM_CH2_A_PIN;
    ch[1].pins.pwmB     = PWM_CH2_B_PIN;
    ch[1].pins.sig      = FB_SIG_CH2_PIN;
    ch[1].pins.current  = V_CURR_CH2_PIN;

  long adcOff[2] = {0,0};
  for(int i = 0; i < 10; i++){
    adcOff[0] += analogRead(ch[0].pins.current);
    adcOff[1] += analogRead(ch[1].pins.current);
    delay(10);
  }
adc.icOffset[0] = adcOff[0] / 10;
adc.icOffset[1] = adcOff[1] / 10;
}


void loop() { // use create TaskPinnedToCore
  encoder_main();
  oled_main();

  if(ioflag){readIRQ();}
  serialRead();
  rtc_main();
  adc_main();
  IO_main();
  // put your main code here, to run repeatedly:

}
