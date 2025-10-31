/*
pre start check & dependencies
(chPtr->testMode == MOVE_TMDC) dcMax > dcMin?
(chPtr->testMode == MOVE_SIG) sigMax > sigMin ? 5V enabled? 5V fault? open_ms>0?
open_ms >= 0?  (for eval step size) 0 only ok for MOVE_TMDC
sustain_ms >= 0?
close_ms>= 0?  (for eval step size) 0 only ok for MOVE_TMDC
open_ms + sustain_ms + close_ms >= 3*stepSize_ms ?
cycle_ms >= 4*stepSize_ms ?
dc min >= -4095 ?
dcMax <= 4096
*/

void enduranceTest(int channelIndex) {enduranceTest( &ch[channelIndex]);} 

void enduranceTest(channel* chPtr) {

   
  if (!chPtr->enduranceEn) { return; }// Exit if endurance test is not enabled

  uint8_t initialMovePhase = chPtr->movePhase; // Store initial movePhase for detecting phase change

  unsigned long currentMillis = millis();
  if (currentMillis < chPtr->stepTimer) {  return; } // Check if step time has elapsed

  chPtr->stepTimer = currentMillis + chPtr->stepSize_ms; // set time for next step
//-------------------------------------===================={Move Phase: OPEN}====================-------------------------------------//
  if (chPtr->movePhase == MP_OPEN) {
    chPtr->open_meas = currentMillis - chPtr->mpTimer_ms ;
    if (chPtr->testMode == MOVE_TMDC) {// Time-based: Check if open_ms time has elapsed
      if (chPtr->open_ms == 0) {  chPtr->dutyCycle = chPtr->dcMax; nextPhase(chPtr); } // set pwm instantly
      else {
        chPtr->dutyCycle += chPtr->step_dc_open; // Ramp up duty cycle
        if (chPtr->dutyCycle >= chPtr->dcMax) {  chPtr->dutyCycle = chPtr->dcMax;  nextPhase(chPtr); }
      }
    } 
    else if(chPtr->testMode == MOVE_SIG){ // Signal-based: Check if sigMax reached
      if (chPtr->open_ms == 0) { chPtr->dutyCycle = chPtr->dcMax;} 
      else { chPtr->dutyCycle += chPtr->step_dc_open; }
      if (chPtr->signal_mV >= chPtr->sigMax) { chPtr->open_meas = currentMillis - chPtr->mpTimer_ms ; nextPhase(chPtr); }
    }
    setPWM(chPtr);
  } 

//-------------------------------------===================={Move Phase: Sustain}====================-------------------------------------//
  else if (chPtr->movePhase == MP_SUSTAIN) {// Hold duty cycle, wait for sustain_ms
    if (chPtr->sustain_ms == 0 || currentMillis >= chPtr->mpTimer_ms + chPtr->sustain_ms) { chPtr->movePhase = MP_CLOSE; chPtr->mpTimer_ms = currentMillis; }  // No change to dutyCycle
  }
//-------------------------------------===================={Move Phase: CLOSE}====================-------------------------------------//
  else if (chPtr->movePhase == MP_CLOSE) {
    chPtr->close_meas = currentMillis - chPtr->mpTimer_ms;
    if (chPtr->testMode == MOVE_TMDC) {// Time-based: Check if close_ms time has elapsed
      
      if (chPtr->close_ms == 0) { chPtr->dutyCycle = chPtr->dcMin; chPtr->close_meas = 0; nextPhase(chPtr); } // set pwm instantly
      else {
        chPtr->dutyCycle -= chPtr->step_dc_close; // Ramp down duty cycle
        if (chPtr->dutyCycle <= chPtr->dcMin) { 
          chPtr->dutyCycle = chPtr->dcMin;  

          nextPhase(chPtr); // 
          }
      }
    } 
    else if (chPtr->testMode == MOVE_SIG) {// MOVE_SIG -Signal-based: Check if sigMin reached
      if (chPtr->close_ms == 0) {  chPtr->dutyCycle = chPtr->dcMin; } 
      else { chPtr->dutyCycle -= chPtr->step_dc_close;  }
      if (chPtr->signal_mV <= chPtr->sigMin) { nextPhase(chPtr); }
    }
    setPWM(chPtr);
  } 
//-------------------------------------===================={Move Phase: DELAY}====================-------------------------------------//
  else if (chPtr->movePhase == MP_DELAY) { // Set duty cycle to 0 (disable PWM)
    chPtr->dutyCycle = 0;
    setPWM(chPtr);
    int sum_ms = (chPtr->open_meas + chPtr->sustain_ms + chPtr->close_meas); // add up passed time
    chPtr->delay_ms = chPtr->cycle_ms > sum_ms ? (chPtr->cycle_ms - sum_ms) : 0;// Calculate delay_ms

    if (currentMillis >= chPtr->mpTimer_ms + chPtr->delay_ms) {// Check if delay_ms time has elapsed
      nextPhase(chPtr);
      chPtr->mpTimer_ms = currentMillis;
      chPtr->stepCount++; // Increment stepCount at end of cycle
    }
  }
  // Increment stepCount and check stop condition
  if (chPtr->movePhase != initialMovePhase) { evaluateStepSize(chPtr,initialMovePhase); } // evaluate step size only when movephase changed (aka end of a phase)
  if (chkStop(chPtr)) { return; }
}

void nextPhase(channel * ch){
      if(ch->movePhase == MP_OPEN   ){ch->movePhase = MP_SUSTAIN ;}
 else if(ch->movePhase == MP_SUSTAIN){ch->movePhase = MP_CLOSE ;}
 else if(ch->movePhase == MP_CLOSE  ){ch->movePhase = MP_DELAY ;}
 else if(ch->movePhase == MP_DELAY  ){ch->movePhase = MP_OPEN ;}
 ch->mpTimer_ms = millis(); // reset move phase timer
}
// enum errorTypes{ERR_NONE, ERR_FAULT5V, ERR_SIG_UNPLAUSIBLE, ERR_CURRENT, ERR_PWM_EXCEEDED, ERR_MOVEPHASE_STUCK,ERR_VSYS };
//enum status{STATE_INACTIVE,STATE_RUNNING,STATE_FINISHED,STATE_ERROR};
//   bool fault5v = false;
//   uint8_t error = ERR_NONE;
//   uint8_t status = STATE_STOPPED
//   enduranceEn
bool chkStop(channel * chPtr){
  if(!chPtr->enduranceEn){return false;}
  if(chPtr->close_meas > chPtr->cycle_ms || chPtr->open_meas > chPtr->cycle_ms){chPtr->error = ERR_VALVE_STUCK;}
  if(millis()  - chPtr->mpTimer_ms > (chPtr->cycle_ms * 2)){chPtr->error = ERR_MOVEPHASE_STUCK;}
  if(chPtr->testMode == MOVE_SIG && chPtr->movePhase == MP_OPEN  && chPtr->dutyCycle > chPtr->dcMax){chPtr->error = ERR_PWM_EXCEEDED;}
  if(chPtr->testMode == MOVE_SIG && chPtr->movePhase == MP_CLOSE && chPtr->dutyCycle < chPtr->dcMin){chPtr->error = ERR_PWM_EXCEEDED;}
  // chPtr->error = ERR_NONE; 
  // chPtr->error = ERR_SIG_UNPLAUSIBLE; // --> own evaluation function --> chk if flag is set
  // chPtr->error = ERR_CURRENT; // --> own evaluation function --> chk if flag is set
  
  // chPtr->error = ERR_VSYS // --> own watchdog function --> chk if flag is set
  // chPtr->status=STATE_INACTIVE;
  // chPtr->status=STATE_INACTIVE;
  // chPtr->status=STATE_ERROR;

  if(chPtr->error != ERR_NONE){ //if any error flag is set --> stop test endurance test will stop 
    chPtr->status = STATE_ERROR;
    setIO(getChIdx(chPtr),IO_EN_PWM, false);
    setIO(getChIdx(chPtr),IO_EN_5V, false);
    chPtr->enable5v = false; 
    chPtr->enablePWM = false;
    chPtr->enduranceEn = false;
    return true;
  }

  // if (millis() - ch->mpTimer_ms > ch->cycle_ms){} // movePhase hängt --> ggf erst testen wenn step size evaluation ok
  return false;

  //  (ch->movePhase == MP_OPEN || ch->movePhase == MP_CLOSE  ) --> @ MOVE_SIG check for timeout oder pwm max min !
  //chk sig steigung
  //chk current steigung
   //   ch->step_dc_open // abs val
}

void evaluateStepSize(channel * chPtr, uint8_t evalMovePhase){

  if(evalMovePhase == MP_OPEN && chPtr->open_ms !=  0){//neither evaluate step size for sustain nor delay phase nor instant duty cycle change
    if(!IN_RANGE8(chPtr->open_meas, chPtr->open_ms)){// is open_meas out of range of +/- 12,5% of open_ms
      chPtr->step_dc_open = chPtr->step_dc_open * (chPtr->open_meas/chPtr->open_ms);// adjust step size by delta Time factor      
    }
  }
  else if(evalMovePhase == MP_CLOSE && chPtr->close_ms !=  0){//neither evaluate step size for sustain nor delay phase nor instant duty cycle change
    if(!IN_RANGE8(chPtr->close_meas, chPtr->close_ms)){// is open_meas out of range of +/- 12,5% of open_ms
      chPtr->step_dc_close = chPtr->step_dc_close * (chPtr->close_meas/chPtr->close_ms);// adjust step size by delta Time factor
    }
  }
  else{return;} 
// ch->open_ms ==  0 && 
// if(evalMovePhase == MP_OPEN)
//  (ch->open_meas + ch->sustain_ms + ch->close_meas);
//   ch->dcMin;
//   ch->dcMax;
}

channel chLast[2];
void chkStates(channel * chPtr){ chkStates(getChIdx(chPtr)); }

void chkStates(int8_t idx){



//if (chPtr->enduranceEn) {} --> ask to stop endurance first befor changeing values

//  chLast[idx].fault5v && !ch[idx].fault5v  // --> clear led
// !chLast[idx].fault5v && ch[idx].fault5v //--> show msgBox set led

  if(chLast[idx].enable5v  != ch[idx].enable5v){setIO(idx, IO_EN_5V, ch[idx].enable5v);}
  if(chLast[idx].error     != ch[idx].error && ch[idx].error != ERR_NONE){} // --> oled show error msg once
  if(chLast[idx].pwmFreq   != ch[idx].pwmFreq ){changePwmFreq(&ch[idx]);}
  if(chLast[idx].dutyCycle != ch[idx].dutyCycle ){setPWM(&ch[idx]);}
  if(chLast[idx].enablePWM != ch[idx].enablePWM ){
    if(ch[idx].enablePWM){ start_continuous(ch[idx].pins.current); setIO(idx,IO_EN_PWM,true); }
    else{stop_continuous(ch[idx].pins.current); setIO(idx,IO_EN_PWM,false);}
  }
  // if(chLast[idx]. != ch[idx]. ){}
  // if(chLast[idx]. != ch[idx]. ){}

chLast[idx] = ch[idx];

}

/* 
@ void enduranceTest()
log 
abs(rms current) ,@ 8bit -> 10A/255 = 0,04A precision 
signal , @ 8bit  -> 5V/255 = 0,02V precision
step size, 
dutycyle
entweder 

Edit via graph:
X = time
open_ms
sustain_ms
close_ms
delay_ms

(chPtr->testMode == MOVE_TMDC) --> y = dutycycle pwm 
(chPtr->testMode == MOVE_SIG) --> y = V(sig)
*/

//void setPWM(channel * ch){} --> pwm tab
// ERR_, ERR_, ERR_, ERR_, ERR_, ERR_, ERR_,
/*
Bedingungen für chkStop(channel * channel), die bekannt sind:

Zyklusanzahl erreicht:
  Prüfe, ob stepCount >= TEST_CYCLES ist. Du hast erwähnt, dass stepCount pro Kanal der Zykluszähler ist und chkStop prüft, ob die Testzyklen abgeschlossen sind (when > TEST_CYCLES = test finished). TEST_CYCLES ist eine externe Konstante oder ein Wert, der nicht in der Struct definiert ist, aber von chkStop verwendet wird.

Stromüberschreitung:
  Prüfe, ob current_mA > currentStop. Du hast bestätigt, dass current_mA extern live aktualisiert wird und currentStop der maximale RMS-Strom in mA ist. Wenn der Strom diesen Schwellwert überschreitet, soll der Test gestoppt werden (implizit aus der Struct-Definition und der Frage 12).

Zeitwerte außerhalb des akzeptablen Bereichs:
  Prüfe, ob open_meas, close_meas und delay_ms im akzeptablen Bereich liegen, um festzustellen, ob das AGR feststeckt oder schwergängiger wird (Antwort 9). Dies impliziert, dass chkStop die gemessenen Zeiten (open_meas, close_meas) gegen erwartete Werte oder Toleranzen prüft (z. B. Abweichung von open_ms, close_ms oder erwarteten Zykluszeiten). Genauere Toleranzen sind nicht spezifiziert, aber dies ist Teil der Evaluierung.

Endurance Test deaktiviert:
  Prüfe, ob enduranceEn == false. Obwohl enduranceTest bei !enduranceEn sofort zurückkehrt, könnte chkStop dies zusätzlich prüfen, um sicherzustellen, dass der Test gestoppt wird, falls enduranceEn während der Ausführung extern deaktiviert wird.

Spekulative Ideen für chkStop:

Signalfehler in MOVE_SIG:
  Es könnte geprüft werden, ob in MOVE_SIG die Signale signal_mV nicht innerhalb eines Timeout-Fensters sigMin oder sigMax erreichen (z. B. open_meas > open_ms * 2 oder ähnlich). Du hast in Frage 13 erwähnt, dass open_meas/close_meas pro Iteration aktualisiert werden, damit chkStop Fehler wie ein blockiertes AGR erkennen kann. Ein Timeout könnte also ein Kriterium sein, falls das Signal nicht erreicht wird.

Phasenübergangsfehler:
  Prüfe, ob die Phasenwechsel (z. B. movePhase) korrekt erfolgen, indem die Zeit in einer Phase (über mpTimer_ms) gegen eine maximale Dauer geprüft wird. Dies könnte feststellen, ob das System in einer Phase hängen bleibt (z. B. durch Hardwarefehler).

Spannungs-/Signalplausibilität:

Prüfe, ob signal_mV plausible Werte liefert (z. B. innerhalb 0–5000 mV). Werte außerhalb könnten auf einen Sensorfehler hinweisen, was den Test stoppen sollte.

PWM-Fehler:
  Prüfe, ob dutyCycle innerhalb von [dcMin, dcMax] liegt, falls doch ein Clamping nötig ist (obwohl du in Frage 4 gesagt hast, dass dies nicht nötig ist, könnte chkStop dies als Sicherheitsmaßnahme prüfen).

Zeitliche Konsistenz des Zyklus:
  Prüfe, ob die gesamte Zykluszeit (open_meas + sustain_ms + close_meas + delay_ms) stark von cycle_ms abweicht (z. B. > ±10 %), um systematische Abweichungen oder Drift zu erkennen.

Hardware-Fehler:
  Prüfe fault5v (aus der Struct), um festzustellen, ob ein Fehler in der 5V-Versorgung vorliegt, was den Test stoppen sollte.

  Diese spekulativen Ideen sind nicht explizit in deiner Beschreibung enthalten, aber sie basieren auf typischen Anforderungen für Dauerlauf-Tests im Automotive-Bereich und der Struct-Definition. Falls du weitere Details zu chkStop hast oder spezifische Bedingungen hinzufügen möchtest, lass es mich wissen!
*/

