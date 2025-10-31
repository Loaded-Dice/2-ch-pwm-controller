
// void rtc_setup(){

//   if (!RTC.begin(21, 22)) { // SDA=GPIO21, SCL=GPIO22
//     Serial.println("DS1307 nicht gefunden!");
//     while (1);
//   }

//   // Prüfe, ob der RTC läuft
//   if (!RTC.isRunning()) {
//     Serial.println("DS1307 Oszillator gestoppt!");
//    while (1);
//   }


//   // if (RTC.chipPresent()) {
//   //   rtcFound = true;
//   //   Serial.println("RTC successfully detected"); 
//   if (RTC.read(tm)){ setSyncProvider(RTC.get); timeIsSet = true;  }   // the function to get the time from the RTC - auto sync after 300s?
//   else{timeIsSet = false; disp = DISP_SETTIME;  }
//   //   }
//   // else{Serial.println("Unable to detect the RTC"); rtcFound = false; }

// }


void rtc_setup(){
  if (RTC.chipPresent()) {
    rtcFound = true;
    Serial.println("RTC successfully detected"); 
    if (RTC.read(tm)){ setSyncProvider(RTC.get); timeIsSet = true;  }   // the function to get the time from the RTC - auto sync after 300s?
    else{timeIsSet = false; disp = DISP_SETTIME;  }
    }
  else{Serial.println("Unable to detect the RTC"); rtcFound = false; }

}

void rtc_main(){
if(!timeIsSet) return;
  EVERY_N_SECONDS(60){
    
    buff[0] = '\0';
    sprintf(buff, "%02d.%02d.%02d %02d:%02d", day(), month(), year() % 100, hour(), minute());
    // PRINT buff to LCD
  }
}

tmElements_t getMinDate(){
   if(timeIsSet){return tm;}
  tmElements_t tm_min;
  if(getCompileTime(__TIME__, __DATE__, &tm_min)){ Serial.println("Using compile time"); return tm_min;}
  else{
    tm_min.Day = 30;
    tm_min.Month = 9;
    tm_min.Year = CalendarYrToTm(2025);
    tm_min.Hour = 16;
    tm_min.Minute = 03 ;
    tm_min.Second = 10 ;
    Serial.println("Using hardcoded time");
    return tm_min;
  }
}

bool validDate(tmElements_t *date) {
  if (date->Second > 59) return false;  // Sekunden: 0-59
  if (date->Minute > 59) return false;  // Minuten: 0-59
  if (date->Hour > 23) return false;    // Stunden: 0-23
  if (date->Day < 1 || date->Day > 31) return false;  // Tag: 1-31
  if (date->Month < 1 || date->Month > 12) return false;  // Monat: 1-12
  if (date->Year < 1970 - 1970) return false;  // Jahr: ab 1970 (TimeLib.h verwendet Offset von 1970)
 
  int actualYear = date->Year + 1970; // Berechne tatsächliches Jahr (tmElements_t speichert Jahr als Offset von 1970)

  bool isLeapYear = (actualYear % 4 == 0 && actualYear % 100 != 0) || (actualYear % 400 == 0);  // Prüfe Schaltjahr
  const byte daysInMonth[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; // Array mit Tagen pro Monat (Index 0 wird nicht verwendet, Monate 1-12)

  if (date->Month == 2) {  // Prüfe Februar (Schaltjahr: 29 Tage, sonst 28)
    if (isLeapYear && date->Day > 29) return false;
    if (!isLeapYear && date->Day > 28) return false;
  } else {
    // Prüfe Tage für andere Monate
    if (date->Day > daysInMonth[date->Month]) return false;
  }

  return true;
}

const char *monthName[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

bool getCompileTime(const char *strTime,const char *strDate, tmElements_t * tmComp){
  int Hour, Min, Sec;
  char Month[12];
  int Day, Year;
  uint8_t monthIndex;

  if (sscanf(strTime, "%d:%d:%d", &Hour, &Min, &Sec) != 3) return false;
  if (sscanf(strDate, "%s %d %d", Month, &Day, &Year) != 3) return false;
  for (monthIndex = 0; monthIndex < 12; monthIndex++) {if (strcmp(Month, monthName[monthIndex]) == 0){break;}}
  if (monthIndex >= 12) return false;
  
  tmComp->Day = Day;
  tmComp->Month = monthIndex + 1;
  tmComp->Year = CalendarYrToTm(Year);
  tmComp->Hour = Hour;
  tmComp->Minute = Min;
  tmComp->Second = Sec;
  return true;
}


// Enum for the editable fields
enum EditField { DAY_FIELD, MONTH_FIELD, YEAR_FIELD, HOUR_FIELD, MIN_FIELD, SEC_FIELD,DONE_FIELD , CANCEL_FIELD, FIELD_COUNT };

// Function to handle blinking effect
void applyBlinkEffect(bool isEditMode, bool blinkOn) {
  if (isEditMode) {
    u8g2.setFontMode(1);// Blinking for edit mode
    u8g2.setDrawColor(blinkOn ? 0 : 1);
  } 
  else {
    u8g2.setFontMode(0);// Blinking for selection mode
    u8g2.setDrawColor(blinkOn ? 0 : 1);
  }
}

void drawSetTime() {
// Global variables for managing state
static tmElements_t editTime;
static EditField currentField = DAY_FIELD;
static bool editMode = false;
static bool errorState = false;
static uint32_t lastBlink = 0;
static bool blinkState = false;
static const uint16_t BLINK_INTERVAL = 500; // Blink interval in ms

  
  // Handle blinking
  if (millis() - lastBlink >= BLINK_INTERVAL) {
    blinkState = !blinkState;
    lastBlink = millis();
  }

  // Prepare initial time if not set
  static bool firstRun = true;
  if (firstRun) {
    editTime = getMinDate();
    firstRun = false;
  }

  // Handle encoder input
  int encDelta = getEncDelta();
  if (!editMode) {
    // Selection mode: change field
    currentField = (EditField)wrap((int32_t)currentField + encDelta, 0, FIELD_COUNT - 1);
  } else {
    // Edit mode: modify selected field
    switch (currentField) {
      case DAY_FIELD:    editTime.Day = wrap(editTime.Day + encDelta, 1, 31); break;
      case MONTH_FIELD:  editTime.Month = wrap(editTime.Month + encDelta, 1, 12); break;
      case YEAR_FIELD:   editTime.Year = wrap(editTime.Year + encDelta, 2020 - 1970, 2099 - 1970); break;
      case HOUR_FIELD:   editTime.Hour = wrap(editTime.Hour + encDelta, 0, 23); break;
      case MIN_FIELD:    editTime.Minute = wrap(editTime.Minute + encDelta, 0, 59); break;
      case SEC_FIELD:    editTime.Second = wrap(editTime.Second + encDelta, 0, 59); break;
      default: break;
    }
  }

  // Handle button press
  if (getEncBtn()) {
    if (currentField == CANCEL_FIELD) {
      disp = DISP_MENU;
      firstRun = true;
      editMode = false;
      errorState = false;
      return;
    } else if (currentField == DONE_FIELD) {
      if (validDate(&editTime)) {
        // Write to RTC
        time_t t = makeTime(editTime);
        RTC.write(editTime);
        disp = DISP_MENU;
        firstRun = true;
        editMode = false;
        errorState = false;
        return;
      } else {
        errorState = true;
      }
    } else {
      editMode = !editMode;
      errorState = false;
    }
  }

  // Reset error state on encoder movement
  if (encDelta != 0) {
    errorState = false;
  }

  // Draw title
  u8g2_prepareTxt();
  u8g2.drawStr(0, 0, errorState ? "ungueltige Eingabe" : "Datum/Zeit setzen");

  // Draw date line (DD.MM.YY)
  u8g2_prepareTxt();
  char dateStr[9];
  sprintf(dateStr, "%02d.%02d.%02d", editTime.Day, editTime.Month, editTime.Year % 100);
  
  // Draw the entire date string normally
  u8g2.setFontMode(0);
  u8g2.setDrawColor(1);
  u8g2.drawStr(0, 20, dateStr);
  
  // Overlay highlighted fields
  if (blinkState) {
    if (currentField == DAY_FIELD) {
      applyBlinkEffect(editMode, blinkState);
      u8g2.drawStr(0, 20, "  "); // Highlight DD
      applyBlinkEffect(editMode, false);
      u8g2.drawStr(0, 20, dateStr); // Redraw to preserve other characters
    } else if (currentField == MONTH_FIELD) {
      applyBlinkEffect(editMode, blinkState);
      u8g2.drawStr(3 * fontW, 20, "   "); // Highlight MM
      applyBlinkEffect(editMode, false);
      u8g2.drawStr(0, 20, dateStr);
    } else if (currentField == YEAR_FIELD) {
      applyBlinkEffect(editMode, blinkState);
      u8g2.drawStr(6 * fontW, 20, "  "); // Highlight YY
      applyBlinkEffect(editMode, false);
      u8g2.drawStr(0, 20, dateStr);
    }
  }

  // Draw time line (hh:mm:ss)
  char timeStr[9];
  sprintf(timeStr, "%02d:%02d:%02d", editTime.Hour, editTime.Minute, editTime.Second);
  
  // Draw the entire time string normally
  u8g2.setFontMode(0);
  u8g2.setDrawColor(1);
  u8g2.drawStr(0, 30, timeStr);
  
  // Overlay highlighted fields
  if (blinkState) {
    if (currentField == HOUR_FIELD) {
      applyBlinkEffect(editMode, blinkState);
      u8g2.drawStr(0, 30, "  "); // Highlight hh
      applyBlinkEffect(editMode, false);
      u8g2.drawStr(0, 30, timeStr);
    } else if (currentField == MIN_FIELD) {
      applyBlinkEffect(editMode, blinkState);
      u8g2.drawStr(3 * fontW, 30, "   "); // Highlight mm
      applyBlinkEffect(editMode, false);
      u8g2.drawStr(0, 30, timeStr);
    } else if (currentField == SEC_FIELD) {
      applyBlinkEffect(editMode, blinkState);
      u8g2.drawStr(6 * fontW, 30, "  "); // Highlight ss
      applyBlinkEffect(editMode, false);
      u8g2.drawStr(0, 30, timeStr);
    }
  }

  // Draw symbols (Cancel and OK)
  u8g2_prepareSymbols();
  if (currentField == CANCEL_FIELD && blinkState) {
    applyBlinkEffect(editMode, blinkState);
  }
  u8g2.drawGlyph(17, 50, 0x40); // Cancel symbol
  if (currentField == CANCEL_FIELD && blinkState) {
    applyBlinkEffect(editMode, false); // Reset to normal
  }

  if (currentField == DONE_FIELD && blinkState) {
    applyBlinkEffect(editMode, blinkState);
  }
  u8g2.drawGlyph(100, 50, 0x41); // OK symbol
  if (currentField == DONE_FIELD && blinkState) {
    applyBlinkEffect(editMode, false); // Reset to normal
  }

  u8g2.sendBuffer();
}
//   //u8g2.clearBuffer();
//   EVERY_N_MILLIS(BLINK_INTERVAL){blinkState = !blinkState;}
//   // Handle blinking
//  // if (millis() - lastBlink >= BLINK_INTERVAL) {  blinkState = !blinkState;  lastBlink = millis(); }

//   // Prepare initial time if not set
//   static bool firstRun = true;
//   if (firstRun) { editTime = getMinDate(); firstRun = false; }

//   // Handle encoder input
//   int encDelta = getEncDelta();
//   if (!editMode) {
//     // Selection mode: change field
//     currentField = (EditField)wrap((int32_t)currentField + encDelta, 0, FIELD_COUNT - 1);
//   } else {
//     // Edit mode: modify selected field
//     switch (currentField) {
//       case DAY_FIELD:    editTime.Day = wrap(editTime.Day + encDelta, 1, 31); break;
//       case MONTH_FIELD:  editTime.Month = wrap(editTime.Month + encDelta, 1, 12); break;
//       case YEAR_FIELD:   editTime.Year = wrap(editTime.Year + encDelta, 2020 - 1970, 2099 - 1970); break;
//       case HOUR_FIELD:   editTime.Hour = wrap(editTime.Hour + encDelta, 0, 23); break;
//       case MIN_FIELD: editTime.Minute = wrap(editTime.Minute + encDelta, 0, 59); break;
//       case SEC_FIELD: editTime.Second = wrap(editTime.Second + encDelta, 0, 59); break;
//       default: break;
//     }
//   }

//   // Handle button press
//   if (getEncBtn()) {
//     if (currentField == CANCEL_FIELD) {disp = DISP_MENU; firstRun = true;  editMode = false; errorState = false; return; } 
//     else if (currentField == DONE_FIELD) {
//       if (validDate(&editTime)) {
//         time_t t = makeTime(editTime);
//         RTC.write(editTime);// Write to RTC
//         disp = DISP_MENU;
//         firstRun = true;
//         editMode = false;
//         errorState = false;
//         return;
//       } 
//       else { errorState = true; }
//     } 
//     else { editMode = !editMode; errorState = false; }
//   }

//   if (encDelta != 0) { errorState = false; }  // Reset error state on encoder movement
//   // Draw title
//   u8g2_prepareTxt();
//   u8g2.drawStr(0, 0, errorState ? "ungueltige Eingabe" : "Datum/Zeit setzen");
//   // Draw date line (DD.MM.YY)
//   u8g2_prepareTxt();
//   char dateStr[9];
//   sprintf(dateStr, "%02d.%02d.%02d", editTime.Day, editTime.Month, editTime.Year % 100);
//   for (int i = 0; i < 8; i++) {
//     bool highlight = false;
//     if (i == 0 || i == 1) highlight = (currentField == DAY_FIELD && blinkState);
//     else if (i == 3 || i == 4) highlight = (currentField == MONTH_FIELD && blinkState);
//     else if (i == 6 || i == 7) highlight = (currentField == YEAR_FIELD && blinkState);
//     if (highlight) { applyBlinkEffect(editMode, blinkState); }
//     u8g2.drawStr(i * fontW, 20, &dateStr[i], 1);
//     if (highlight) { applyBlinkEffect(editMode, false);} // Reset to normal
//   }

//   // Draw time line (hh:mm:ss)
//   char timeStr[9];
//   sprintf(timeStr, "%02d:%02d:%02d", editTime.Hour, editTime.Minute, editTime.Second);
//   for (int i = 0; i < 8; i++) {
//     bool highlight = false;
//     if (i == 0 || i == 1) highlight = (currentField == HOUR_FIELD && blinkState);
//     else if (i == 3 || i == 4) highlight = (currentField == MIN_FIELD && blinkState);
//     else if (i == 6 || i == 7) highlight = (currentField == SEC_FIELD && blinkState);
    
//     if (highlight) { applyBlinkEffect(editMode, blinkState); }
//     u8g2.drawStr(i * fontW, 30, &timeStr[i], 1);
//     if (highlight) { applyBlinkEffect(editMode, false);} // Reset to normal   
//   }

//   // Draw symbols (CANCEL_FIELD and DONE_FIELD)
//   u8g2_prepareSymbols();
//   if (currentField == CANCEL_FIELD && blinkState) {applyBlinkEffect(editMode, blinkState);}
//   u8g2.drawGlyph(17, 50, 0x40); // CANCEL_FIELD symbol
//   if (currentField == CANCEL_FIELD && blinkState) { applyBlinkEffect(editMode, false);} // Reset to normal  
//   if (currentField == DONE_FIELD && blinkState) { applyBlinkEffect(editMode, blinkState); }
//   u8g2.drawGlyph(100, 50, 0x41); // DONE_FIELD symbol
//   if (currentField == DONE_FIELD && blinkState) {applyBlinkEffect(editMode, false);} // Reset to normal
//   u8g2.sendBuffer();
// }
