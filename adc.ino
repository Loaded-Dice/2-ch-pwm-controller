

void adc_setup() {
  // Start sampling on both channels
  analogContinuousSetWidth(12);
  analogContinuousSetAtten(ADC_11db);

  uint8_t pins[] = {36, 37};
  if (!analogContinuous(pins, 2, 1, 20000, &adcComplete)) {
    Serial.println("ADC INIT FAILED!");
    return;
  }

  xTaskCreatePinnedToCore(adc_read_task, "ADC", 4096, NULL, 1, &ch1_buffer.task_handle, 0);
  analogContinuousStart();

  ch1_buffer.is_running = true;
  // if (start_continuous(V_CURR_CH1_PIN)) { Serial.println("Started continuous sampling on CH1 (GPIO36)"); }
  // else{ Serial.println("Could not start continuous sampling on CH1 (GPIO36)"); }  
  // if (start_continuous(V_CURR_CH2_PIN)) { Serial.println("Started continuous sampling on CH2 (GPIO37)"); }
  // else{ Serial.println("Could not start continuous sampling on CH2 (GPIO37)"); }
}

void adc_main() { // read each 5 or 10 ms
  EVERY_N_MILLIS(500){
    if(ch1_buffer.is_running){Serial.print(ch[0].signal_mV); Serial.print('\t'); Serial.print(ch[0].rms_mA);Serial.print('\t'); Serial.print(ch[0].p2p_mA);Serial.print('\t'); }
    if(ch2_buffer.is_running){Serial.print(ch[1].signal_mV); Serial.print('\t'); Serial.print(ch[1].rms_mA);Serial.print('\t'); Serial.print(ch[1].p2p_mA);Serial.print('\t'); }
  }
  if(ch1_buffer.is_running){EVERY_N_MILLIS(ch[CH1IDX].stepSize_ms){readCurrent(CH1IDX); readSig(CH1IDX);}}
  if(ch2_buffer.is_running){EVERY_N_MILLIS(ch[CH2IDX].stepSize_ms){readCurrent(CH2IDX); readSig(CH2IDX);}}
}
void readSig(uint8_t idx){
  // assuming sigIn ---- 1k ---- adc--- 1k8 --- gnd
  if(ch[idx].enable5v && !ch[idx].fault5v){
    int meas_mV = (analogRead(ch[idx].pins.sig) * 1800 / 2800);
     ch[idx].signal_mV = meas_mV;
  }
  else{ch[idx].signal_mV = 0;}
}

// bool start_continuous(int pin) {
//   ChannelBuffer *ch = (pin == V_CURR_CH1_PIN) ? &ch1_buffer : (pin == V_CURR_CH2_PIN) ? &ch2_buffer : NULL;
//   if (!ch) {Serial.print("Invalid Pin ");Serial.println(pin); return false;} // Invalid pin or already running
//   if (ch->is_running) { Serial.print("Task Already Running on pin ");Serial.println(pin); return false;} // Invalid pin or already running
//   ch->is_running = true;
  
//   if (ch1_buffer.is_running || ch2_buffer.is_running) {// Only start ADC if at least one channel is active
//     analogContinuousSetWidth(12); // 12-bit resolution
//     analogContinuousSetAtten(ADC_11db); // 0–3.3V range
//   // Setup ADC continuous mode
//   if (!analogContinuous(adc_pins, adc_pins_count, adc.average_n_readings , adc.sample_rate, &adcComplete)) {  Serial.print("analogContinuous() returned false for pin ");Serial.println(pin); ch->is_running = false; return false;}
//     // Start reading task on Core 0 if not already running
//   if (!ch1_buffer.task_handle) {
//       xTaskCreatePinnedToCore( adc_read_task, "AdcReadTask",  4096,  NULL,  1, &ch1_buffer.task_handle, 0); // Core 0
//     }
//     analogContinuousStart();
//   }
//   return true;
// } 

// Stop continuous sampling for a given pin
bool stop_continuous(int pin) {
  ChannelBuffer *ch = (pin == V_CURR_CH1_PIN) ? &ch1_buffer : (pin == V_CURR_CH2_PIN) ? &ch2_buffer : NULL;
  if (!ch || !ch->is_running) { return false; } // Invalid pin or not running
  ch->is_running = false;
  if (!ch1_buffer.is_running && !ch2_buffer.is_running) { analogContinuousStop(); } // Stop ADC if no channels are active
  return true;
}

// Reading task (runs on Core 0)
void adc_read_task(void *parameter) {
  adc_continuous_data_t *result = NULL;
  
  while (ch1_buffer.is_running || ch2_buffer.is_running) {
    if (adc_conversion_done) { 
      adc_conversion_done = false;
      if (analogContinuousRead(&result, 0)) {// Read ADC data
        for (int i = 0; i < adc_pins_count; i++) {
          ChannelBuffer *ch = (result[i].pin == V_CURR_CH1_PIN) ? &ch1_buffer : &ch2_buffer;
          if (ch->is_running) {  ch->buffer[ch->write_idx] = result[i].avg_read_raw;  ch->write_idx = (ch->write_idx + 1) % ADC_BUFF_SIZE; } // Store averaged raw value in ringbuffer
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(1)); // Yield to other tasks
  }
  vTaskDelete(NULL);
}

void readCurrent(uint8_t idx){

  int16_t samples[adc.read_n_samples];
  uint16_t num_samples = read_samples(ch[idx].pins.current, (uint16_t*)samples, adc.read_n_samples);   // Lese Samples direkt in int16_t-Array mit Cast
  if (num_samples > 0) {
    ch[idx].rms_mA = rms_current(samples, adc.read_n_samples, adc.icOffset[idx]);  
    ch[idx].p2p_mA = amplitude_current(samples, adc.read_n_samples, adc.icOffset[idx]);
    }


}

uint16_t read_samples(int pin, uint16_t *output, uint16_t max_samples) {// Read samples from the ringbuffer (returns number of samples read)
  ChannelBuffer *ch = (pin == V_CURR_CH1_PIN) ? &ch1_buffer : (pin == V_CURR_CH2_PIN) ? &ch2_buffer : NULL;
  if (!ch) { return 0; } // Invalid pin
  uint16_t count = 0;
  while (ch->read_idx != ch->write_idx && count < max_samples) {
    output[count++] = ch->buffer[ch->read_idx];
    ch->read_idx = (ch->read_idx + 1) % ADC_BUFF_SIZE;
  }
  return count;
}

int16_t amplitude_current(const int16_t *samples, uint16_t sampleCount, uint16_t Voffset) {
    if (!samples || sampleCount == 0) return 0.0f;
    int16_t minVal = INT16_MAX;
    int16_t maxVal = INT16_MIN;
    for (uint16_t i = 0; i < sampleCount; ++i) {
        int32_t val = int32_t(samples[i]) - Voffset;
        if (val < minVal) minVal = val;
        if (val > maxVal) maxVal = val;
    }
    float amplitude = float(maxVal - minVal) * 0.5f;
    amplitude = amplitude / 2048.0f * 10.0f; // in Ampere
    return (int16_t)(1000.0 * amplitude);  // in mA 
}

// read RMS current in mA
int16_t rms_current(const int16_t *samples, uint16_t sampleCount, uint16_t Voffset) {
    if (!samples || sampleCount == 0) return 0.0f;
    int64_t sum = 0;
    for (uint16_t i = 0; i < sampleCount; ++i) { sum += (int32_t(samples[i]) - Voffset); } // Verschiebung und summierung des adc (0 to 4096 --> -2048 to 2047) (= -10A to 10A)
    float dc = float(sum) / sampleCount;
    int64_t sum_sq_diff = 0;
    for (uint16_t i = 0; i < sampleCount; ++i) { float diff = float(samples[i]) - Voffset - dc;  sum_sq_diff += int64_t(diff * diff); }
    float rms = sqrtf(float(sum_sq_diff) / sampleCount);
    rms =  rms / 2048.0f * 10.0f; // in Ampere
    return (int16_t)(1000.0 * rms);  // in mA 
}
