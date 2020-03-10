#include <Rotary.h>
#include <Wire.h>
#include <LCD.h>
#include <LiquidCrystal_I2C.h>

// input pins rotary encoder 1 
int DT = 2;
int CLK = 3;
int pushButton1 = 4;

// input pins rotary encoder 2 

int DT2 = 5;
int CLK2 = 6;
int pushButton2 = 7;

// buzzer pin
int buzzer = 8;

// main button pin

int startButton = 9;

// led pin

int led = 10;

// timer counter
float counter = 1;
float last_counter = -1.0;
unsigned long last_time = 0;
int timec = 0;
bool running = false;
unsigned long start_strip;
int strip_step;
char unsigned nsteps = 6;
float current_step_time;
bool refresh_strip = false;

// precision counter
int counter2 = 1;
float precision_list[] = {1.0,3.0,6.0,9.0,12.0};

// burn counter
float counter3 = 1;
float last_counter3 = 0;
int counter4 = 1;
int last_counter4 = 0;

// precisione f-stop
float precision = 1/precision_list[0];
float last_precision = -1.0;

// pushbutton 1 last read
unsigned long lastread1 = 0;

// pushbutton 2 last read
unsigned long lastread2 = 0;

// pushbutton start last read
unsigned long lastread3 = 0;

// modes
int mode = 0;
int last_mode = -1;
int nmodes = 3;

// istanza Rotary per encoder 1
Rotary rotary1 = Rotary(DT, CLK);

// encoder 2
Rotary rotary2 = Rotary(DT2, CLK2);

LiquidCrystal_I2C lcd(0x27, 2, 1, 0, 4, 5, 6, 7, 3, POSITIVE); 

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2); 
  lcd.clear();
  lcd.setBacklight(HIGH);
  // attivo gli interrupt per l'encoder 1
  //attachInterrupt(0, rotate1, CHANGE);
  //attachInterrupt(1, rotate1, CHANGE);
  
  // attivo la resistenza di pullup sui
  // pushbutton
  pinMode(pushButton1, INPUT);
  digitalWrite(pushButton1, HIGH);
  pinMode(pushButton2, INPUT);
  digitalWrite(pushButton2, HIGH);
  pinMode(startButton, INPUT_PULLUP);
}

void loop() {
  if (! running) {
    button1();
    button2();
    button3();
    // lettura rotary encoders
    rotate1();
    rotate2();
  }
  precision = 1/precision_list[counter2];
  String precision_label = String(precision_list[counter2]);
  precision_label.replace(".00","");
  switch (mode) {
    case 0: //normal mode
    {
      if ((counter != last_counter) | (precision != last_precision) | (mode != last_mode)) { 
        last_counter = counter;
        last_precision = precision;
        last_mode = mode;
        lcd.clear();
        lcd.setCursor(0, 0); 
        lcd.print("Normal"); 
        lcd.setCursor( 0, 1 ); 
        lcd.print(counter);
        lcd.print(" f:1/");
        lcd.print(precision_label);
      }
      countdown();
      break;  
    }
    case 1: // strip mode
    {
      float fstops[nsteps];
      calc_fstops(nsteps,precision,counter,fstops);
      if ((counter != last_counter) | (precision != last_precision) | (mode != last_mode) | (refresh_strip)) {
        last_counter = counter;
        last_precision = precision;
        last_mode = mode;
        refresh_strip = false;
        //Serial.println("F-stops:");
        //for (int i=0;i<nsteps;i++) {
        //  Serial.println(fstops[i]);
        //}
        lcd.clear();
        lcd.setCursor(0, 0); 
        lcd.print("Strip ");
        lcd.print(nsteps);
        lcd.print(" f:1/"); 
        lcd.print(precision_label);
        lcd.setCursor( 0, 1 ); 
        lcd.print(fstops[0]);
        lcd.print(" -> ");
        lcd.print(fstops[nsteps-1]);
        strip_step = 0;
      } 
      strip(fstops,nsteps);
      break;
    } 
    case 2: //burn mode
    {
      if (mode != last_mode) {
        counter3 = counter;
      }
      if ((counter3 != last_counter3) | (counter4 != last_counter4) | (precision != last_precision) | (mode != last_mode)) {
        last_counter3 = counter3;
        last_counter4 = counter4;
        last_precision = precision;
        last_mode = mode;
        //Serial.println(counter);
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Burn +");
        lcd.print(counter4);
        lcd.print("/");
        lcd.print(precision_label);
        lcd.setCursor(0, 1);
        lcd.print(counter3);
        lcd.print(" -> ");
        lcd.print(counter3*pow(2,counter4*precision));
      }
      burn();
      break;
    }
  }
}


void calc_fstops(int steps, float increment, float basetime,float *fstops) {
  int i;
  float time;
  time = basetime;
  fstops[0] = time;
  for (i=1;i<steps;i++) {
    time = time*pow(2,increment);
    fstops[i] = time;
  }
}

void strip(float *fstops, int n){
  unsigned long current_time = millis();
  if (strip_step == 0) {
    current_step_time = fstops[0]*1000;
  }else{
    current_step_time = (fstops[strip_step]-fstops[strip_step-1])*1000;
  }
   
  if (running && strip_step <= n && (current_time - start_strip >= current_step_time)) {
    //Serial.println(fstops[strip_step]);
    //Serial.println(current_step_time);
    strip_step++;
    digitalWrite(led,LOW);
    running = false;
    if (strip_step < n) {
      tone(buzzer, 1319, 50);
      lcd.clear();
      lcd.setCursor(0, 0); 
      lcd.print("Step ");
      lcd.print(strip_step);
      lcd.print("/");
      lcd.print(n);
      lcd.setCursor( 0, 1 );
      lcd.print("Push START");
    }else {
      tone(buzzer, 1760, 150);
      //Serial.println("END");
      lcd.clear();
      lcd.setCursor(0, 0); 
      lcd.print("All steps ");
      lcd.setCursor( 0, 1 );
      lcd.print("completed");
      delay(2000);
      refresh_strip = true;
    }
  }
}

void burn() {
  unsigned long current_time = millis();
  if (running && timec > 0 && ((current_time - last_time >= 100))) {
    last_time = current_time;
    timec--;    
  }else if (running && timec == 0) {
    //Serial.println(last_time);
    digitalWrite(led, LOW);
    Serial.println("END");
    tone(buzzer, 1760, 150);
    running = false;
    counter3 = counter3*pow(2,counter4*precision);
  }
}

void countdown() {
  unsigned long current_time = millis();
  if (running && timec > 0 && ((current_time - last_time >= 100))) {
    last_time = current_time;
    timec--;    
  }else if (running && timec == 0) {
    //Serial.println(last_time);
    digitalWrite(led, LOW);
    //Serial.println("END");
    tone(buzzer, 1760, 150);
    running = false;
  }
}

void button1() {
    // lettura bottone encoder 1
    int reading1 = digitalRead(pushButton1);
    if (reading1 == LOW){
      // debouncing
      if ((millis() - lastread1) > 250){
        mode += 1;
        if (mode > nmodes-1) {
          mode = nmodes-1;
        }
        //Serial.println(mode);
        lastread1 = millis();
      }
    }
}

void button2() {
      // lettura bottone encoder 2
    int reading2 = digitalRead(pushButton2);
    if (reading2 == LOW){
      // debouncing
      if ((millis() - lastread2) > 250){
        mode -= 1;
        if (mode < 0){
          mode = 0;
        }
        lastread2 = millis();
      }
    }
}

void button3() {
    // lettura bottone start
    int reading3 = digitalRead(startButton);
    if (reading3 == LOW){
      // debouncing
      if ((millis() - lastread3) > 250){
        switch (mode) {
          case 0:
          {
            timec = counter*10;
            running = true;
            //Serial.println("Starting timer");
            last_time = millis();
            digitalWrite(led, HIGH);
            lastread3 = millis();
          }
            break;
          case 1:
          {
            running = true;
            lastread3 = millis();
            //strip_step = 0;
            //Serial.println("Starting timer");
            start_strip = millis();
            digitalWrite(led,HIGH);
          }
            break;
          case 2:
          {
            Serial.println("Starting timer");
            running = true;
            lastread3 = millis();
            timec = (counter3*pow(2,counter4*precision)-counter3)*10;
            digitalWrite(led, HIGH);
          }
            break;
        }

      }
    }
}

// rotate is called anytime the rotary inputs change state.
void rotate1() {
  unsigned char result = rotary1.process();
  if (result == DIR_CW) {
    switch (mode){
      case 0:
      case 1:
        counter = counter*pow(2,precision);
        if (counter > 60) {
          counter = 60;
        }
        break;
      case 2:
        counter4++;
        if (counter4 > 25) {
          counter4 = 25;
        }
        break;
    }  
  } else if (result == DIR_CCW) {
    switch (mode){
      case 0:
      case 1:
        counter = counter/pow(2,precision);
        if (counter < 1) {
          counter = 1;
        }
        break;
      case 2:
        counter4--;
        if (counter4 < 1){
          counter4 = 1;
        }
    }
  }
}

void rotate2(){
  unsigned char result = rotary2.process();
  if (result == DIR_CW) {
    counter2++;
    switch (mode){
      case 0:
      case 1:
      case 2:
        if (counter2 > 4) {
          counter2 = 4;
        }
        break;
    }
    //Serial.println(counter2);
  } else if (result == DIR_CCW) {
    counter2--;
    switch (mode){
      case 0:
      case 1:
      case 2:
        if (counter2 > 4) {
          counter2 = 4;
        }
        if (counter2 < 0) {
          counter2 = 0;
        }
        break;
    }
  }   
}
