void setupPWM() {
ch[0].pins.pwmA = PWM_CH1_A_PIN;  //27 // GPIO27, ADC2_CH7, TOUCH7, RTC_GPIO17, EMAC_RX_DV
ch[0].pins.pwmB = PWM_CH1_B_PIN;  //26 // GPIO26, DAC_2, ADC2_CH9,RTC_GPIO7, EMAC_RXD1
ch[1].pins.pwmA = PWM_CH2_A_PIN;  //25 // GPIO25, DAC_1, ADC2_CH8,RTC_GPIO6, EMAC_RXD0
ch[1].pins.pwmB = PWM_CH2_B_PIN;  //33 // GPIO33, ADC1_CH5, TOUCH8, RTC_GPIO8, 32K_XN (32.768 kHz crystal oscillator output)
pinMode(ch[0].pins.pwmA,OUTPUT);
pinMode(ch[0].pins.pwmB,OUTPUT);
pinMode(ch[1].pins.pwmA,OUTPUT);
pinMode(ch[1].pins.pwmB,OUTPUT);

ledcAttach(ch[0].pins.pwmA, ch[0].pwmFreq, PWM_AGR_DEPTH);
ledcAttach(ch[0].pins.pwmB, ch[0].pwmFreq, PWM_AGR_DEPTH);
ledcAttach(ch[1].pins.pwmA, ch[1].pwmFreq, PWM_AGR_DEPTH);
ledcAttach(ch[1].pins.pwmB, ch[1].pwmFreq, PWM_AGR_DEPTH);

ledcWrite(ch[0].pins.pwmA, 0);
ledcWrite(ch[0].pins.pwmB, 0);
ledcWrite(ch[1].pins.pwmA, 0);
ledcWrite(ch[1].pins.pwmB, 0);

ledcAttach(PWM_FAN_PIN, PWM_FAN_FREQ, PWM_FAN_DEPTH);
ledcWrite(PWM_FAN_PIN, 0);
}


void setPWM(uint8_t chIdx, int duty){  // duty from - 4095 to 4095
  if(chIdx != 0 && chIdx != 1 )return;
  ch[chIdx].dutyCycle = CLAMP(duty,-4095,4095);
  setPWM(&ch[chIdx]);
}

void setPWM(channel * chPtr){
  int dutyA = 0;
  int dutyB = 0;
       if(chPtr->dutyCycle > 0){dutyA = chPtr->dutyCycle;}
  else if(chPtr->dutyCycle < 0){dutyB = abs(chPtr->dutyCycle);}
  ledcWrite(chPtr->pins.pwmA, chPtr->swapAB ? dutyB : dutyA);
  ledcWrite(chPtr->pins.pwmB, chPtr->swapAB ? dutyA : dutyB);
}

void setFan_p(int16_t val){ val = CLAMP(val,0,100) * 255 / 100; ledcWrite(PWM_FAN_PIN, val);}

void changePwmFreq(int8_t chIdx, int freqHz){ch[chIdx].pwmFreq = freqHz; changePwmFreq(&ch[chIdx]);}


void changePwmFreq(channel * chPtr){
  ledcChangeFrequency(chPtr->pins.pwmA, chPtr->pwmFreq, PWM_AGR_DEPTH);
  ledcChangeFrequency(chPtr->pins.pwmB, chPtr->pwmFreq, PWM_AGR_DEPTH);
}

