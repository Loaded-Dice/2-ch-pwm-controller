bool val_b = false;
bool isbool(String txt){if(txt == "ON" || txt == "OFF" || txt == "1" || txt == "0"){return true;} else {return false;}}
bool getbool(String txt){if(txt == "ON" || txt == "1"){return true;}return false;}
bool isBoolStr(const char* s) {
  return (strcmp(s, "ON") == 0 || strcmp(s, "OFF") == 0 ||
          strcmp(s, "1") == 0 || strcmp(s, "0") == 0 ||
          strcmp(s, "TRUE") == 0 || strcmp(s, "FALSE") == 0);
}

bool getBoolVal(const char* s) {
  return (strcmp(s, "ON") == 0 || strcmp(s, "1") == 0 || strcmp(s, "TRUE") == 0);
}
String inputString = "";

void serialRead() {
  // while (Serial.available()) {
  //   char inChar = (char)Serial.read();
  //   if (inChar == '\n') { serialHandler(inputString); inputString = ""; }
  //   else{inputString += inChar;}
  // }
if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    serialHandler(input.c_str());  // Nur .c_str() übergeben!
  }
}

void serialHandler(const char* input) {
  char msg[64];
  strncpy(msg, input, sizeof(msg) - 1);
  msg[sizeof(msg) - 1] = '\0';

  // Trim und zu Uppercase (ohne String-Kopien)
  int len = strlen(msg);
  int start = 0, end = len - 1;
  while (start < len && (msg[start] == ' ' || msg[start] == '\t' || msg[start] == '\n' || msg[start] == '\r')) start++;
  while (end >= start && (msg[end] == ' ' || msg[end] == '\t' || msg[end] == '\n' || msg[end] == '\r')) end--;
  if (start > end) {
    Serial.println("leer");
    return;
  }
  memmove(msg, msg + start, end - start + 1);
  msg[end - start + 1] = '\0';

  for (int i = 0; msg[i]; i++) {
    msg[i] = toupper(msg[i]);
  }

  // CMD und Rest trennen
  char* cmd = msg;
  char* comma = strchr(msg, ',');
  if (!comma) {
    // Befehle ohne Parameter: z. B. READALL, READFAULT
    if (strcmp(cmd, "READALL") == 0) {
      uint8_t values = PCF.read16();
      Serial.print("READALL: ");
      for (int i = 15; i >= 0; i--) Serial.print((values >> i) & 1);Serial.print(" ");
      Serial.println();
      return;
    }
    if (strcmp(cmd, "READFAULT") == 0) {
      readIRQ();
      return;
    }
    Serial.println("CMD ohne ','");
    return;
  }
  *comma = '\0';  // Trennt CMD von Werten
  char* values = comma + 1;

  // --- Befehle mit Channel (val1 = Channel) ---
  if (strcmp(cmd, "5V") == 0 || strcmp(cmd, "PWM") == 0 || strcmp(cmd, "SETPWM") == 0) {
    int8_t selCh;
    char valStr[16] = {0};

    if (strcmp(cmd, "SETPWM") == 0) {
      int duty;
      if (sscanf(values, "%hhd,%d", &selCh, &duty) != 2) {
        Serial.println("SETPWM: CHANNEL,VALUE");
        return;
      }
      if (selCh < 0 || selCh > 1) { Serial.println("SETPWM: CHANNEL 0 oder 1");return;  }
      if (duty < -4095 || duty > 4095) {Serial.println("SETPWM: -4095..4095"); return;
      }
      setPWM(selCh, duty);
      Serial.print("PWM Ch"); Serial.print(selCh + 1);
      Serial.print(" set to "); Serial.println(duty);
    }
    else {
      // 5V oder PWM: val1 = Channel, val2 = ON/OFF
      if (sscanf(values, "%hhd,%15s", &selCh, valStr) != 2) {   Serial.println("5V/PWM: CHANNEL,ON/OFF");   return;  }
      if (selCh < 0 || selCh > 1) { Serial.println("CHANNEL 0 oder 1");  return; }
      if (!isBoolStr(valStr)) { Serial.println("ON/OFF/1/0/TRUE/FALSE"); return; }
      bool state = getBoolVal(valStr);

      if (strcmp(cmd, "5V") == 0) {
        setIO(selCh, IO_EN_5V, state);
        Serial.print("5V Ch"); Serial.print(selCh + 1); Serial.println(state ? " On" : " Off");
      } else {
        setIO(selCh, IO_EN_PWM, state);
        Serial.print("PWM Ch"); Serial.print(selCh + 1); Serial.println(state ? " On" : " Off");
      }
    }
  }

  // --- Befehle ohne Channel (PCF direkt) ---
  else if (strcmp(cmd, "WRITE") == 0) {
    int pin, state;
    if (sscanf(values, "%d,%d", &pin, &state) != 2) { Serial.println("WRITE: PIN,STATE"); return; }
    if (pin < 0 || pin > 15) { Serial.println("PIN 0-15"); return;  }
    if (state != 0 && state != 1) {
      Serial.println("STATE 0 oder 1");
      return;
    }
    PCF.write(pin, state);
    Serial.print("WRITE P"); Serial.print(pin); Serial.println(state ? " = 1" : " = 0");
  }

  else if (strcmp(cmd, "READ") == 0) {
    int pin = atoi(values);
    if (pin < 0 || pin > 15) {  Serial.println("READ: PIN 0-15"); return; }
    uint8_t value = PCF.read(pin);
    Serial.print("READ P"); Serial.print(pin); Serial.print(" = "); Serial.println(value);
  }
  // --- Unbekannt ---
  else {  Serial.print("unbekannt: ");  Serial.println(cmd);  }
}

// void serialHandler(const char* input) {
//   char msg[64];
//   strncpy(msg, input, sizeof(msg) - 1);
//   msg[sizeof(msg) - 1] = '\0';

//   // In Großbuchstaben umwandeln und Whitespace entfernen
//   bool inWord = false;
//   int writePos = 0;
//   for (int i = 0; msg[i] != '\0'; i++) {
//     char c = msg[i];
//     if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
//       if (inWord) inWord = false;
//       continue;
//     }
//     if (!inWord) {
//       inWord = true;
//     }
//     msg[writePos++] = toupper(c);
//     if (writePos >= sizeof(msg) - 1) break;
//   }
//   msg[writePos] = '\0';
//   if (writePos < 3) {
//     Serial.println("zu kurz");
//     return;
//   }

//   // Kanal prüfen: 1 oder 2 → selCh = 0 oder 1
//   int8_t selCh = msg[0] - '1';  // '1' → 0, '2' → 1
//   if (selCh < 0 || selCh > 1 || msg[1] != ',') {
//     Serial.println("falscher Kanal");
//     return;
//   }

//   // Kommando und Wert trennen
//   char* cmdStart = msg + 2;
//   char* comma = strchr(cmdStart, ',');
//   if (!comma) {
//     Serial.println("kein Wert");
//     return;
//   }
//   *comma = '\0';  // Trennt cmd von val
//   char* valStr = comma + 1;

//   // --- Kommandos ---
//   if (strcmp(cmdStart, "5V") == 0 && isBoolStr(valStr)) {
//     bool state = getBoolVal(valStr);
//     setIO(selCh, IO_EN_5V, state);
//     Serial.print("5V Ch"); Serial.print(selCh + 1); Serial.println(state ? " On" : " Off");
//   }
//   else if (strcmp(cmdStart, "PWM") == 0 && isBoolStr(valStr)) {
//     bool state = getBoolVal(valStr);
//     setIO(selCh, IO_EN_PWM, state);
//     Serial.print("PWM Ch"); Serial.print(selCh + 1); Serial.println(state ? " On" : " Off");
//   }
//   else if (strcmp(cmdStart, "SETPWM") == 0) {
//     int duty = atoi(valStr);  // -4095 bis 4095
//     if (duty >= -4095 && duty <= 4095) {
//       setPWM(selCh, duty);
//       Serial.print("PWM Ch"); Serial.print(selCh + 1);
//       Serial.print(" set to "); Serial.println(duty);
//     } else {
//       Serial.println("SETPWM: -4095..4095");
//     }
//   }
//   else if (strcmp(cmdStart, "SETPWM%") == 0) {
//     // TODO: Implementiere Prozent → z.B. -100..100
//     // int percent = atoi(valStr);
//     // int duty = map(percent, -100, 100, -4095, 4095);
//     Serial.println("SETPWM% noch nicht implementiert");
//   }
//   else if (strcmp(cmdStart, "READFAULT") == 0) {
//     readIRQ();
//   }
//   else if (strcmp(cmdStart, "WRITE") == 0) {
//   int pin, state;
//   if (sscanf(valStr, "%d,%d", &pin, &state) != 2) {
//     Serial.println("WRITE: PIN,STATE erwartet");
//     return;
//   }
//   if (pin < 0 || pin > 7) {
//     Serial.println("WRITE: PIN 0-7");
//     return;
//   }
//   if (state != 0 && state != 1) {
//     Serial.println("WRITE: STATE 0 oder 1");
//     return;
//   }

//   PCF.write(pin, state);
//   Serial.print("WRITE P"); Serial.print(pin);
//   Serial.println(state ? " = 1" : " = 0");
// }

// else if (strcmp(cmdStart, "READ") == 0) {
//   int pin = atoi(valStr);
//   if (pin < 0 || pin > 7) {
//     Serial.println("READ: PIN 0-7");
//     return;
//   }

//   uint8_t value = PCF.read(pin);
//   Serial.print("READ P"); Serial.print(pin);
//   Serial.print(" = "); Serial.println(value);
// }
//   else {
//     Serial.print("unbekanntes Kommando: ");
//     Serial.println(cmdStart);
//   }
// }