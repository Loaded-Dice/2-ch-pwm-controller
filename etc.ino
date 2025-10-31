

int8_t getChIdx(channel* chPtr){ return ( chPtr == &ch[0] ? 0 : 1 );} 



char attrBuf[21];
const char * i2char10(int ival){ attrBuf[0] = '\0'; itoa(ival/10,attrBuf,10); strcat(attrBuf,"."); itoa(ival%10,&attrBuf[strlen(attrBuf)],10); return attrBuf; }
const char * i2char100(int ival){
  attrBuf[0] = '\0'; 
  itoa(ival/100,attrBuf,10); 
  strcat(attrBuf,"."); 
  if(ival%100 < 10){strcat(attrBuf,"0");}
  itoa(ival%100,&attrBuf[strlen(attrBuf)],10); 
  return attrBuf; 
  }
  
const char * i2char(int ival){attrBuf[0] = '\0'; itoa(ival,&attrBuf[strlen(attrBuf)],10);  return attrBuf;}

int bound(int val,int min, int max){if(val < min){val=min;}else if(val > max){val=max;} return val;}
int bound(int val,int min, int max, bool wrapVal){ if(!wrapVal){ return bound(val, min, max); } else{ return wrap(val,min,max);}}

int32_t wrapIdx(int32_t val, int32_t min, int32_t max) {return wrap(val,min,max-1);}
int32_t wrap(int32_t val, int32_t min, int32_t max) {
    int32_t range = max - min + 1;
    if (val < min) { val += range * ((min - val) / range + 1); }
    return min + (val - min) % range;
}

int32_t shortestDistance(int32_t idx1, int32_t idx2, int32_t arrSize) {
    int32_t dist = (idx2 - idx1 + arrSize) % arrSize;
    int32_t revDist = (idx1 - idx2 + arrSize) % arrSize;
    if (dist <= revDist) {  return dist; } 
    else { return -revDist; }
}

int32_t distPositive(int32_t idx1, int32_t idx2, int32_t arrSize){ return (idx2 - idx1 + arrSize) % arrSize; }
int32_t distNegative(int32_t idx1, int32_t idx2, int32_t arrSize){ return (idx1 - idx2 + arrSize) % arrSize;}

