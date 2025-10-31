
void IO_setup(){
  Serial.begin(115200);
  Serial.println(__FILE__);
  Serial.print("PCF8575_LIB_VERSION:\t");
  Serial.println(PCF8575_LIB_VERSION);

  pinMode(INT_I2C_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(INT_I2C_PIN), pcf_irq, FALLING);
  if (!PCF.begin()){ Serial.println("could not initialize...");  }
  if (!PCF.isConnected()){ Serial.println("=> not connected"); }
  else{Serial.println("=> connected!!");}
}

void IO_main(){ if(ioflag){ readIRQ(); ioflag = false; }}



// IO EXPANDER - PCF8575TS/1,112 Out 5V
// P00 Enable PWM ch1 // out
// P01 Fault  5V  ch1 // IN
// P02 Enable 5V  ch1 // out
// P17 Enable PWM ch2 // out
// P16 Enable 5V  ch2 // out
// P15 Fault  5V  ch2 // IN

void setIO(int8_t ch, int8_t ioAlias, bool state){

         if(ch == 0 && ioAlias == IO_EN_5V){ PCF.write(2, state);} //P02 = idx 2
    else if(ch == 0 && ioAlias == IO_EN_PWM){PCF.write(0, state);} //P00 = idx 0
    else if(ch == 1 && ioAlias == IO_EN_5V){ PCF.write(14, state);} //P16 = idx 14
    else if(ch == 1 && ioAlias == IO_EN_PWM){PCF.write(15, state);} //P17 = idx 15

}

void readIRQ(){//P01 = idx 1 = falult ch1, P15 = idx 13 = ch2 fault
  ch[0].fault5v = PCF.read(1);
  ch[1].fault5v = PCF.read(13);
if(ch[0].fault5v){
  setIO(0, IO_EN_5V, false);
  ch[0].enable5v = false; 
  ch[0].error = ERR_FAULT5V; // endurance test will stop @ chkStop()
  }
if(ch[1].fault5v){
  setIO(1, IO_EN_5V, false);
  ch[1].enable5v = false; 
  ch[1].error = ERR_FAULT5V; // endurance test will stop @ chkStop()
  }  
  

  Serial.print("Ch1 5V Fault: ");Serial.print(ch[0].fault5v ? "no" : "yes");Serial.print('\t');
  Serial.print("Ch2 5V Fault: ");Serial.print(ch[1].fault5v ? "no" : "yes");
  Serial.println();

}