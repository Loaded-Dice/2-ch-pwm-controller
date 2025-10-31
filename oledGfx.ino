  
  //uint16_t DEGTO16(int32_t theta) { return (WRAPDEG(theta) * 182);}
  uint16_t DEGTO16(int32_t theta) { return (wrap(theta,0,360) * 182);}
  uint16_t WRAPDEG(int32_t theta) { if(theta < 0 ){while(theta < 0){theta += 360;}} else if(theta >= 360){theta = theta % 360;} return (theta);}
  uint16_t DEG10TO16(int32_t theta) { return (wrap(theta,0,3600) * 18204/1000);}
  uint16_t DEG16TODEG10(int32_t theta) { return (wrap(theta,0,65535) * 10 / 182 );} //65535
  
int16_t sin16(uint16_t theta) {
    static const uint16_t base[] = { 0, 6393, 12539, 18204, 23170, 27245, 30273, 32137 };
    static const uint8_t slope[] = { 49, 48, 44, 38, 31, 23, 14, 4 };
    uint16_t offset = (theta & 0x3FFF) >> 3; // 0..2047
    if (theta & 0x4000) offset = 2047 - offset;
    uint8_t section = offset / 256; // 0..7
    uint16_t b = base[section];
    uint8_t m = slope[section];
    uint8_t secoffset8 = (uint8_t)(offset) / 2;
    uint16_t mx = m * secoffset8;
    int16_t y = mx + b;
    if (theta & 0x8000) y = -y;
    return y;
}

int16_t cos16(uint16_t theta) { return sin16(theta + 16384);}

// void drawSliderH(uint8_t x,uint8_t y, uint8_t w, uint8_t  ){}
// void drawGraph(){}


void draw_vBar(uint8_t xPos, uint8_t yPos,uint8_t bar_w, uint8_t bar_h, int16_t p_filled ){draw_bar(xPos, yPos, bar_w,  bar_h,  p_filled, true);}

void draw_hBar(uint8_t xPos, uint8_t yPos,uint8_t bar_w, uint8_t bar_h, int16_t p_filled ){draw_bar(xPos, yPos, bar_w,  bar_h,  p_filled, false);}

void draw_bar(uint8_t xPos, uint8_t yPos,uint8_t bar_w, uint8_t bar_h, int16_t p_filled, bool is_v ){

  u8g2.setDrawColor(1);
  u8g2.drawFrame(xPos, yPos, bar_w+4, bar_h+4);
  u8g2.setDrawColor(0);
  u8g2.drawPixel(xPos, yPos);
  u8g2.drawPixel(xPos +bar_w+3 , yPos);
  u8g2.drawPixel(xPos, yPos+bar_h+3);
  u8g2.drawPixel(xPos +bar_w+3,  yPos+bar_h+3);
  int16_t fill = map(abs(p_filled),0,100,0,is_v ? bar_h : bar_w);
  u8g2.setDrawColor(1);
       if(p_filled > 0 && is_v ){u8g2.drawBox(xPos+2, yPos+bar_h+2 - fill , bar_w, fill);}
  else if(p_filled > 0 && !is_v){u8g2.drawBox(xPos+2, yPos+2, fill, bar_h);}
  else if(p_filled < 0 && is_v ){u8g2.drawBox(xPos+2, yPos+2, bar_w, fill);}
  else if(p_filled < 0 && !is_v){u8g2.drawBox(xPos+2+bar_w-fill, yPos+2, fill,bar_h);}

}

void u8g2_prepare() {u8g2_prepareTxt();}
void u8g2_prepareTxt(){u8g2_prepare(TXT_5_8);}
void u8g2_prepareTitle(){u8g2_prepare(TITLE_7_13);}
void u8g2_prepareArrow(){u8g2_prepare(ARROW_8_8);}
void u8g2_prepareValAdj() { u8g2_prepare(VALADJ_14_14);}
void u8g2_prepareSymbols() { u8g2_prepare(VALADJ_14_14);}

void u8g2_prepare(const uint8_t  *font){u8g2_prepare(font,false,1);}
void u8g2_prepare(const uint8_t font){
  switch(font){
    case TXT_5_8      : u8g2_prepare(u8g2_font_5x8_tf,false,1); break;
    case VALADJ_14_14 : u8g2_prepare(u8g2_font_twelvedings_t_all,true,1); break;
    case ARROW_8_8    : u8g2_prepare(u8g2_font_open_iconic_arrow_1x_t,false,1); break;
    case TITLE_7_13    : u8g2_prepare(u8g2_font_7x13B_tf,true,1);break;
    default           : u8g2_prepare(u8g2_font_5x8_tf,false,1); break; 
  }
}
void u8g2_prepare(const uint8_t  *font, bool centered, uint8_t lenSpace){
  u8g2.setFont(font); 
  fontW = u8g2.getMaxCharWidth(); 
  fontH = u8g2.getMaxCharHeight();
  fontSpace = lenSpace;
  u8g2.setDrawColor(1);
  u8g2.setFontDirection(0);
  if(centered){u8g2.setFontPosCenter();}  // u8g2.setFontPosCenter(); // u8g2.setFontPosBaseline();
  else{u8g2.setFontPosTop();}
}




  void drawArc(int xcenter, int ycenter, int r_arc, int32_t degStart, int32_t degEnd, bool clockwise, uint8_t arcWidth) {
      bool precise = (r_arc > 50);
      int8_t dir;
      degStart = WRAPDEG(degStart);
      degEnd = WRAPDEG(degEnd);
           if((degStart > degEnd) && clockwise){degEnd +=360; dir = 1;}
      else if((degStart > degEnd) && !clockwise){dir = -1;}     
      else if((degStart < degEnd) && clockwise){dir = 1;}
      else if((degStart < degEnd) && !clockwise){degStart +=360; dir = -1;}
      else{return;}
    //  if(precise){degStart *= 182; degEnd *= 182;}
      int32_t arcFrom = precise ? (degStart * 182) : degStart;
      int32_t arcTo = precise ? (degEnd * 182) : degEnd;
      while(true){
        if((dir == -1 && arcFrom <= arcTo) || (dir == 1 && arcFrom >= arcTo)){break;}
        for (uint8_t w = 0; w < arcWidth; w++) {
          drawArcPoint16(xcenter, ycenter, r_arc + w,precise ? arcFrom : arcFrom*182);
        }
        arcFrom += dir;
      }
  }
  
  void drawArcPoint16(int xcenter, int ycenter, int32_t r_arc, int32_t theta) {
      static int xlast = -1;
      static int ylast = -1;
      int32_t xnew = xcenter + (((int32_t)cos16(theta) * r_arc) / 32767);
      int32_t ynew = ycenter + (((int32_t)sin16(theta) * r_arc) / 32767);
      if (xnew == xlast && ynew == ylast) {return;} // skip when already drawn
      u8g2.drawPixel(xnew,ynew);   
      xlast = xnew; ylast = ynew;
   }
  
  
  void drawScale(int xcenter, int ycenter, int r_arc, int32_t degStart, int32_t degEnd, int scaleMinVal, int scaleMaxVal,int scaleStep, int shortLineLen,int longLineLen, bool numInsideArc){
        degStart = WRAPDEG(degStart);
        degEnd = WRAPDEG(degEnd);
           if(degStart > degEnd){degEnd +=360; }
        bool longLine = true;
        for( int markVal = scaleMinVal; markVal < scaleMaxVal+1 ; markVal += scaleStep){
            int32_t theta = map(markVal, scaleMinVal, scaleMaxVal, degStart, degEnd);
            theta *= 182;
            int mark_len = longLine ? longLineLen : shortLineLen ;
            int32_t sin16_theta = (int32_t)sin16(theta);
            int32_t cos16_theta = (int32_t)cos16(theta);
            int32_t x1 = (int32_t)xcenter + ((cos16_theta * (int32_t)r_arc)  / 32767);
            int32_t y1 = (int32_t)ycenter + ((sin16_theta * (int32_t)r_arc)  / 32767);
            int32_t x2 = (int32_t)xcenter + ((cos16_theta * (int32_t)(r_arc - mark_len)) / 32767);
            int32_t y2 = (int32_t)ycenter + ((sin16_theta * (int32_t)(r_arc - mark_len)) / 32767);
            u8g2.drawLine(x1, y1, x2, y2);
            if(longLine){ // draw tiny indicator numer every 2nd step
              int32_t relDistNum = numInsideArc ? -1*(mark_len + 3) : 5 ;
              int32_t x3 = (int32_t)xcenter + ((cos16_theta * (int32_t)(r_arc + relDistNum)) / 32767);
              int32_t y3 = (int32_t)ycenter + ((sin16_theta * (int32_t)(r_arc + relDistNum))  / 32767);
              drawTinyNum(x3, y3 ,markVal, true);
            }
            longLine = !longLine;
    }
  }
  // posIsCenter set to true when xPos & yPos are where the  center of number needs to be
  void drawTinyNum(uint8_t xPos, uint8_t yPos,int number, bool posIsCenter){
      String numStr = String(number);
      if(posIsCenter){xPos -= ((numStr.length() * 3 + numStr.length()-1 )/2); yPos -= 2;}
        for (int i = 0; i < numStr.length(); i++) {
          u8g2.drawXBMP(xPos, yPos, 3, 5,tinyNums[numStr.charAt(i)-48]);
          xPos+=4;
        }
  }

  void dotted_hLine(int x, int y, int length) {
  int step = (length > 0) ? 1 : -1;
  int abs_length = abs(length);
  for (int i = 0; i < abs_length; i++) {
    int px = x + i * step;
    if (i % 2 == 0) { u8g2.drawPixel(px, y);  }
  }
}

void dotted_vLine(int x, int y, int length) {
  int step = (length > 0) ? 1 : -1;
  int abs_length = abs(length);
  for (int i = 0; i < abs_length; i++) {
    int py = y + i * step;
    if (i % 2 == 0) { u8g2.drawPixel(x, py); }
  }
}
