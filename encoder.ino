void encoder_setup(void) { 
  pinMode(ENC_BTN_PIN, INPUT_PULLUP);
//  attachInterrupt(digitalPinToInterrupt(ENC_BTN_PIN), encBtn_irq FALLING);
    // configure pcnt hardware counter for encoder rotation
    pcnt_unit_config_t unit_config = {   // Configure PCNT unit
        .low_limit = -32767,
        .high_limit = 32767,
        .flags = {
            .accum_count = 1, // Enable accumulation
        },
    };
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_config, &enc.pcnt_unit));

    pcnt_chan_config_t chan_config = {
        .edge_gpio_num = enc.pinA, // GPIO39 //34
        .level_gpio_num = enc.pinB, // GPIO34 // 32
    };
    pcnt_channel_handle_t pcnt_chan = NULL;
    ESP_ERROR_CHECK(pcnt_new_channel(enc.pcnt_unit, &chan_config, &pcnt_chan));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(pcnt_chan, PCNT_CHANNEL_EDGE_ACTION_INCREASE,  PCNT_CHANNEL_EDGE_ACTION_DECREASE ));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(pcnt_chan, PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE ));

    pcnt_glitch_filter_config_t filter_config = {.max_glitch_ns = 1000, }; // Approx. 10 cycles at 80MHz -> 1000ns
   
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(enc.pcnt_unit, &filter_config));
    ESP_ERROR_CHECK(pcnt_unit_enable(enc.pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(enc.pcnt_unit));
    ESP_ERROR_CHECK(pcnt_unit_start(enc.pcnt_unit));
    ESP_ERROR_CHECK(gpio_set_intr_type((gpio_num_t)enc.pinA, GPIO_INTR_DISABLE));
    ESP_ERROR_CHECK(gpio_intr_disable((gpio_num_t)enc.pinA));
}

void encoder_main(){

  static int8_t delta = 0;
  enc.val += get_encoder_value();
  if(enc.val > enc.valLast && delta >=0){delta++;}
  // if(enc.val > enc.valLast && delta < 0){delta = 1;}
  if(enc.val < enc.valLast && delta <=0){delta--;}
  // if(enc.val < enc.valLast && delta > 0){delta = -1;}
  if(delta <= -1 || delta >= 1){
    enc.rotFlag = true;
    enc.delta = (delta <= -2) ? enc.delta -1 : enc.delta +1 ;
    delta = 0; 
    Serial.println(enc.val);
  }

  enc.valLast = enc.val;
  if(processEncBtn()){enc.btnFlag = true;}

  if(enc.btnFlag){Serial.println("Button Pressed");enc.btnFlag = false;}
}

int getEncDelta(){
  if(!enc.rotFlag){enc.delta = 0; return 0;}
  else{int result = enc.delta; enc.delta = 0; enc.rotFlag = false; return result;}
}
bool getEncRot(){return enc.rotFlag;}
bool getEncBtn(){ if(!enc.btnFlag){return false;} else{enc.btnFlag =false; return true;}}

int16_t get_encoder_value(void) {

    static int countLast = 0;
    int count = 0;
    ESP_ERROR_CHECK(pcnt_unit_get_count(enc.pcnt_unit, &count));
    if (count != 0) {
        ESP_ERROR_CHECK(pcnt_unit_clear_count(enc.pcnt_unit));
        ESP_ERROR_CHECK(pcnt_unit_start(enc.pcnt_unit)); // Resume is replaced by start
    }
    return (int16_t)count;
}

bool processEncBtn(){
  static bool btnLast = true;
  static unsigned long timer = 0;
  bool btnNew = digitalRead(enc.pinBtn);
  if(!btnLast && btnNew && millis() > timer ){ timer = millis() + 50; btnLast = btnNew; return true; }
  btnLast = btnNew;
  return false;
}