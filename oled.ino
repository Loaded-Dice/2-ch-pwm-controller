void oled_setup(){

  u8g2.begin();
  u8g2.setBusClock(400000L);
  u8g2.enableUTF8Print();
  u8g2.setContrast(contrast) ;
  u8g2.setColorIndex(1);
  u8g2.setDrawColor(1);
  u8g2.clearBuffer();
  u8g2.setBitmapMode(false);
  u8g2.setDrawColor(1);
  u8g2.drawXBMP(0, 0, LOGO_W, LOGO_H, Astemo_Logo_128x64);
  u8g2.sendBuffer();

}
//enum displayMode{DISP_OFF, DISP_LOGO, DISP_DASH,DISP_MENU, DISP_CH1, DISP_CH2, DISP_PREF, DISP_SETTIME, DISP_MSG};

// struct oled_t {
//   uint8_t disp = DISP_OFF;
//   uint8_t dispLast = DISP_OFF;
//   int refresh_ms = 50;
//   unsigned long switchTimer = 0;
//   unsigned long refreshTimer = 0;
// }
// oled_t oled;

void oled_main(){
if(millis() > oled.refreshTimer + oled.refresh_ms){
  //if(!SHOW_LOGO && disp == DISP_LOGO){disp = DISP_DASH;}
  u8g2.clearBuffer();
    switch(oled.disp){
      case DISP_LOGO :      drawLogo(); break;
      case DISP_DASH :      drawDash(); break;
      case DISP_MENU :      drawMenu(); break;
      case DISP_VALADJ :    show_val_adj(); break;
      case DISP_MSG :       showMsgBox(); break;
      case DISP_SETTIME :   drawSetTime();break;
      default:              drawDash();  break;
    } 
  u8g2.sendBuffer();
  if(oled.disp != oled.dispLast){oled.switchTimer = millis();}
  oled.dispLast = oled.disp;
  oled.refreshTimer = millis();
  }
}


void drawLogo(){
  static unsigned long logoTime = 0;
  if(logoTime == 0){ logoTime = millis() + 4000;}
  if(logoTime != 0 && millis() > logoTime){oled.disp=DISP_DASH;}
  u8g2.setBitmapMode(false); //solid
  u8g2.setDrawColor(1);
  u8g2.drawXBMP(0, 0, LOGO_W, LOGO_H, Astemo_Logo_128x64);
}

void drawDash(){

  static uint8_t select = 0;

    if(getEncBtn()){
    switch (select) {
          case 0:      oled.disp = DISP_SETTIME;  break;
          case 1:      oled.disp = DISP_CH1;  break;
          case 2:      oled.disp = DISP_CH2;  break;
          default:            break; //
        }
      }
if(getEncRot()){ select = (select + getEncDelta()  + 3) % 3;}

    u8g2.setDrawColor(1);
    u8g2.drawRFrame( 0,8,64,56,5);//Ch1 box
    u8g2.drawRFrame(64,8,64,56,5);//Ch2 box


switch (select) {
      case 0:      
            u8g2.setDrawColor(0);
            u8g2.drawRBox(17, -4, 93, 15, 5);
            u8g2.setDrawColor(1);
            u8g2.drawRFrame(17, -4, 93, 15, 5);
        break;
      case 1:      
            u8g2.setDrawColor(1);
            u8g2.drawRFrame(0, 0, 17, 12, 5);//Tab-box for ch1
            u8g2.drawVLine(110, 0, 8); // divider time | ch2
            u8g2.setDrawColor(0);
            u8g2.drawBox(1, 4, 15, 20); // combine Tab-box & ch frame
            u8g2.setDrawColor(1);
            u8g2.drawVLine(0, 5, 8);// redraw missing pixel
        break;
      case 2:      
            u8g2.setDrawColor(1);
            u8g2.drawRFrame(111, 0, 17, 12, 5);//Tab-box for ch2
            u8g2.drawVLine(17, 0, 8);// divider time | ch1
            u8g2.setDrawColor(0);
            u8g2.drawBox(112, 4, 15, 20);// combine Tab-box & ch frame
            u8g2.setDrawColor(1);
            u8g2.drawVLine(127, 5, 8);// redraw missing pixel

        break;
      default:            
        break; //
    }


}
void drawMenu(){}
void setTime(){} 


//const char errMsg[3][4][12]={
String msgBoxTxt = "";
uint8_t msgBoxLF = 0;
uint8_t msgX0,msgY0,msgX1,msgY1;


void msgBox(const String txt){
  msgBoxTxt = txt;
  msgBoxLF = 0;
  msgX0 = 0; msgY0 = 0;  //1st line x & y
  msgX1 = 0; msgY1 = 0; //2nd line x & y
  
  uint8_t msgLen = msgBoxTxt.length();
  if (msgLen > 14){u8g2_prepare(u8g2_font_5x8_tf,true,1); }
  else{ u8g2_prepare(u8g2_font_7x13B_tf,true,1); }
  
  uint16_t msg_w = u8g2.getUTF8Width(msgBoxTxt.c_str()) ;
  
  if(msg_w > 115 && msgLen > 14){
    for(int i = 0; i < msgLen/2; i++){ // scanning for first space from the middle
      if(msgBoxTxt.charAt(msgLen/2+i) == ' '){msgBoxLF = msgLen/2+i; break;}
      else if(msgBoxTxt.charAt(msgLen/2-i) == ' '){msgBoxLF = msgLen/2-i; break;}
    }
  }
  if(msgBoxLF != 0){
    msg_w = u8g2.getUTF8Width(msgBoxTxt.substring(0,msgBoxLF).c_str());
    msgX0 = msg_w <= 118 ? ((118-msg_w)/2 + 5) : 5; msgY0 = 17 + 5;
    msg_w = u8g2.getUTF8Width(msgBoxTxt.substring(msgBoxLF+1).c_str());
    msgX1 = msg_w <= 118 ? ((118-msg_w)/2 + 5) : 5; msgY1 = 17 + 15;
  }
  else{
    msg_w = u8g2.getUTF8Width(msgBoxTxt.c_str());
    msgX0 = msg_w <= 118 ? ((118-msg_w)/2 + 5) : 5; msgY0 = 17 + 10;
  }

  oled.dispLast = oled.disp;
  oled.disp = DISP_MSG;
}



void showMsgBox(){
  if(msgBoxTxt == ""){oled.disp = oled.dispLast;}
  u8g2_prepareTxt();
  //void U8G2::drawButtonUTF8(u8g2_uint_t x, u8g2_uint_t y, u8g2_uint_t flags, u8g2_uint_t width, u8g2_uint_t padding_h, u8g2_uint_t padding_v, const char *text)
  // Flags : https://github.com/olikraus/u8g2/wiki/u8g2reference#drawbuttonutf8aaa
  u8g2_prepare(u8g2_font_5x8_tf,true,1);
  u8g2.drawUTF8(20, 11, "Weiter mit Button");
  uint8_t msgLen = msgBoxTxt.length();
  if (msgLen > 14){u8g2_prepare(u8g2_font_5x8_tf,true,1); }
  else{ u8g2_prepare(u8g2_font_7x13B_tf,true,1); }
  u8g2.drawRFrame(2,17,122,45,3);

  if(msgBoxLF != 0){
    u8g2.drawUTF8(msgX0, msgY0, msgBoxTxt.substring(0,msgBoxLF).c_str()); 
    u8g2.drawUTF8(msgX1, msgY1, msgBoxTxt.substring(msgBoxLF+1).c_str()); 
  }
  else{
    u8g2.drawUTF8(msgX0, msgY0, msgBoxTxt.c_str()); 
  }
  u8g2_prepare(u8g2_font_5x8_tf,true,1);
  u8g2.drawButtonUTF8(62, 45, U8G2_BTN_SHADOW1|U8G2_BTN_HCENTER|U8G2_BTN_BW2, 34,  2,  2, "OK" );
  if(getEncBtn()){ oled.disp = oled.dispLast; }
}





// -------======={ VALUE ADJUST FUNCTIONS }=======------- //

void valueAdjust(int32_t valMin,int32_t valMax, int32_t val, int32_t valStep, String descVal, uint8_t valDest){
  valAdj.min = valMin;
  valAdj.max = valMax;
  valAdj.val = val;
  valAdj.val_bak = val;
  valAdj.step = valStep;
  valAdj.descVal = descVal;
  valAdj.valStr = String(abs(valAdj.val));
  valAdj.descBounds =  "( " + (String)valAdj.min + " to " + (String)valAdj.max + " )";
  valAdj.editPos = -1; // start at "back" icon
  valAdj.editMode = false;
  valAdj.doneFlag = false;
  valAdj.valDest = valDest;
  oled.disp = DISP_VALADJ;
  // in_mode = IN_VALADJ;
}

void show_val_adj(){
  
 if(getEncRot()){
     if(valAdj.editMode){valAdj.val= bound(valAdj.val + (getEncDelta() * getPosMag()),valAdj.min,valAdj.max); }
     else{valAdj.editPos = bound(valAdj.editPos + getEncDelta(),-2, valAdj.valStr.length()-1, true);}
    }
  if(getEncBtn()){
      if(valAdj.editPos == -1){valAdj.val = valAdj.val_bak;applyAdjustedVal(); } //change d_mode  "back" icon
      else if(valAdj.editPos == -2){applyAdjustedVal(); ;} //check at mian_inputs if flag is set and change value accordinly
      else if(valAdj.editPos >= 0){
        valAdj.editMode = !valAdj.editMode;
//        if(!valAdj.editMode){setEnc(-1,1,false,1,0);}
//        else{setEnc(-2, valAdj.valStr.length()-1, true, 1, valAdj.editPos);}
        }
      Serial.println("Enc BTN pressed"); 
    }
  // ---==={ description title for adjusting value in bold yellow}===--- //
  u8g2_prepareTitle();
  int16_t descX = (128 - (valAdj.descVal.length() * (fontW+fontSpace)))/2;
  if(descX < 2 ){descX = 2;} //text too long begin at left most
  u8g2.drawUTF8(descX,8,valAdj.descVal.c_str());
  
  // ---==={  destription for value min max / Subtitle }===--- // 
  u8g2_prepareTxt();
  descX = (128 - (valAdj.descBounds.length() * (fontW+fontSpace)))/2;
  u8g2.drawUTF8(descX,16,valAdj.descBounds.c_str());

  // ---==={ draw adjusting number  }===--- //
  u8g2_prepareValAdj();
  valAdj.valStr = String(abs(valAdj.val));
  int digits = valAdj.valStr.length() ;
  static uint8_t digitsLast = digits;
  if(digits != digitsLast){
    valAdj.editPos -= (digitsLast - digits); 
    digitsLast = digits;
    // dont keep magnituge of edit when magnitude element is gone 
    // e.g. -100 with delta at +/- 100, when going down to 0 (one step) set the edit pos delta to +/- 1 
    //aka valAdj.editPos = 0 keep always >= 0 when shifted by inc/dec of value
    if(valAdj.editPos < 0){valAdj.editPos = 0;} 
    }
  
  if(valAdj.val < 0){digits++;} // compensate '-' offset
  int adjNumXStart = 18 + ((112-18 - (digits*(fontW + fontSpace))- fontSpace)/2);
  uint8_t numRefY =34;
  if(adjNumXStart<18){adjNumXStart=18;}
  u8g2.drawGlyph(3, numRefY, VALADJ_BACK); 
  u8g2.drawGlyph(112, numRefY, VALADJ_OK);
  
  uint8_t adjNumX = adjNumXStart;
  if(valAdj.val < 0){u8g2.drawGlyph(adjNumX+3,numRefY,'-'); adjNumX += (fontW + fontSpace);}
  
  for( uint8_t n = 0; n < valAdj.valStr.length(); n++){
    u8g2.drawGlyph(adjNumX, numRefY, valAdj.valStr.charAt(n));
    adjNumX += (fontW + fontSpace);
  }
  // ---==={ draw selecton frame & icons }===--- //
  uint8_t editPosX = valAdj.editPos;
  if(valAdj.val < 0){editPosX++;}// add one for '-' negative sign or blank
  editPosX = editPosX * (fontW + fontSpace);
  if(valAdj.editPos == -2){ u8g2.drawFrame(109, numRefY-7 , 16, 16); u8g2.drawGlyph(112,numRefY + 16,VALADJ_POS); }// ok box
  else if(valAdj.editPos == -1){ u8g2.drawFrame(0, numRefY-7 , 16, 16); u8g2.drawGlyph(3,numRefY + 16,VALADJ_POS); }// back box
  else{
    u8g2.drawFrame(adjNumXStart-3 + editPosX, numRefY-7  , 16, 16);
    if(valAdj.editMode){u8g2.drawGlyph(adjNumXStart + editPosX,numRefY + 16,VALADJ_UPDOWN);}
    else{u8g2.drawGlyph(adjNumXStart + editPosX,numRefY + 16,VALADJ_POS);}
    }
 }

 int8_t getNumAtPos(){
  if(valAdj.editPos < 0){ return valAdj.editPos;}
  else if(valAdj.editPos >= valAdj.valStr.length()){return -2;}
   return  valAdj.valStr.charAt(valAdj.editPos)-48;
 }
 // return the magnitutude of current pos 1/10/100/1000 etc
int getPosMag(){
  uint8_t len = valAdj.valStr.length()-valAdj.editPos;
  switch(len){
  case 5  : return 10000; 
  case 4  : return 1000;
  case 3  : return 100;
  case 2  : return 10;
  default : return 1;
  }
}

void applyAdjustedVal(){
  switch(valAdj.valDest){
    // case IN_MIN :     inConfMenu->minVal = valAdj.val; d_mode = DISP_CFG_INDIR; break;
    // case IN_NEUTRAL : inConfMenu->neutral = valAdj.val; d_mode = DISP_CFG_INDIR; break;
    // case IN_MAX :     inConfMenu->maxVal = valAdj.val;  d_mode = DISP_CFG_INDIR; break;
    // case IN_DEAD :    inConfMenu->dead = valAdj.val;  d_mode = DISP_CFG_INDIR;   break; 
    // case IN_SMOOTH :  inDirCfgMenu->selSmooth = valAdj.val;  d_mode = DISP_CFG_INDIR;   break; 
    // case OUT_SEL:     outCfgMenu->userSet = valAdj.val; d_mode = DISP_CFG_OUT;  break;
    default : break;
  }
}



// void initDateTimeAdjust(){
//   tm = getMinDate();
// }
// enum timeSelect {SEL_RETURN, SEL_DAY, SEL_MONTH, SEL_YEAR, SEL_DONE, SEL_HOUR, SEL_MIN, SEL_SEC, SEL_COUNT};
// uint8_t tSel = 0;
// bool tEdit = false;
// void dateTimeAdjust() {
//   static bool blink = false;
//   EVERY_N_MILLIS(700) {
//     blink = !blink;
//   }
//   int delta = getEncDelta();
//   bool btn = getEncBtn();
//   if (tEdit) {
//     if (delta != 0) {
//       switch (tSel) {
//         case SEL_DAY: tm.Day = wrap(tm.Day + delta, 1, 31); break;
//         case SEL_MONTH: tm.Month = wrap(tm.Month + delta, 1, 12); break;
//         case SEL_YEAR:
//           {
//             int calYear = 1970 + (tm.Year);
//             calYear = wrap(calYear + delta, 2000, 2099);
//             tm.Year = CalendarYrToTm(calYear);
//           }
//           break;
//         case SEL_HOUR: tm.Hour = wrap(tm.Hour + delta, 0, 23); break;
//         case SEL_MIN: tm.Minute = wrap(tm.Minute + delta, 0, 59); break;
//         case SEL_SEC: tm.Second = wrap(tm.Second + delta, 0, 59); break;
//         default: break;
//       }
//     }
//     if (btn) {
//       tEdit = false;
//     }
//   } else {
//     if (delta != 0) {
//       tSel = wrap(tSel + delta, 0, SEL_COUNT - 1);
//     }
//     if (btn) {
//       switch (tSel) {
//         case SEL_RETURN:
//           tm = getMinDate();
//           break;
//         case SEL_DONE:
//           if (validDate(&tm)) {
//             if (RTC.write(tm)) {
//               timeIsSet = true;
//             }
//           }
//           break;
//         default:
//           tEdit = true;
//           break;
//       }
//     }
//   }

//   char buf[16];
//   const int line1_y = 16;
//   const int line2_y = 48;
//   const int space_after_symbol = 4;
//   // Upper line: RETURN, DAY, MONTH, YEAR
//   int x = (128 - (14 + space_after_symbol + 10 + 5 + 10 + 5 + 10)) / 2;
//   u8g2_prepareValAdj();
//   bool should_draw = (tSel != SEL_RETURN || !blink);
//   int w;
//   if (should_draw) {w = u8g2.drawGlyph(x, line1_y, VALADJ_BACK);} 
//   else {w = u8g2.getMaxCharWidth();}
//   x += w + space_after_symbol;
//   u8g2_prepareTxt();
//   u8g2.setFontPosCenter();
//   // DAY
//   sprintf(buf, "%02d", tm.Day);
//   should_draw = (tSel != SEL_DAY || !blink);
//   if (should_draw) {w = u8g2.drawStr(x, line1_y, buf);} 
//   else { w = u8g2.getStrWidth(buf); }
//   x += w;
//   // .
//   w = u8g2.drawStr(x, line1_y, ".");
//   x += w;
//   // MONTH
//   sprintf(buf, "%02d", tm.Month);
//   should_draw = (tSel != SEL_MONTH || !blink);
//   if (should_draw) { w = u8g2.drawStr(x, line1_y, buf); }
//   else {w = u8g2.getStrWidth(buf);  }
//   x += w;
//   // .
//   w = u8g2.drawStr(x, line1_y, ".");
//   x += w;
//   // YEAR
//   sprintf(buf, "%02d", tmYearToY2k(tm.Year));
//   should_draw = (tSel != SEL_YEAR || !blink);
//   if (should_draw) {w = u8g2.drawStr(x, line1_y, buf);} 
//   else { w = u8g2.getStrWidth(buf);  }
//   x += w;
//   // Lower line: HOUR, MIN, SEC, DONE
//   x = (128 - (10 + 5 + 10 + 5 + 10 + space_after_symbol + 14)) / 2;
//   u8g2_prepareTxt();
//   u8g2.setFontPosCenter();
//   // HOUR
//   sprintf(buf, "%02d", tm.Hour);
//   should_draw = (tSel != SEL_HOUR || !blink);
//   if (should_draw) { w = u8g2.drawStr(x, line2_y, buf);} 
//   else { w = u8g2.getStrWidth(buf); }
//   x += w;
//   // :
//   w = u8g2.drawStr(x, line2_y, ":");
//   x += w;
//   // MIN
//   sprintf(buf, "%02d", tm.Minute);
//   should_draw = (tSel != SEL_MIN || !blink);
//   if (should_draw) { w = u8g2.drawStr(x, line2_y, buf); } 
//   else { w = u8g2.getStrWidth(buf); }
//   x += w;
//   // :
//   w = u8g2.drawStr(x, line2_y, ":");
//   x += w;
//   // SEC
//   sprintf(buf, "%02d", tm.Second);
//   should_draw = (tSel != SEL_SEC || !blink);
//   if (should_draw) { w = u8g2.drawStr(x, line2_y, buf);} 
//   else { w = u8g2.getStrWidth(buf); }
//   x += w + space_after_symbol;
//   // DONE symbol
//   u8g2_prepareValAdj();
//   uint16_t glyph = validDate(&tm) ? VALADJ_OK : VALADJ_ERROR;
//   should_draw = (tSel != SEL_DONE || !blink);
//   if (should_draw) {
//     w = u8g2.drawGlyph(x, line2_y, glyph);
//   } else {
//     w = u8g2.getMaxCharWidth();
//   }
//   x += w;
// }