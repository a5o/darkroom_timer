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

// precision counter
int counter2 = 1;
float precision_list[] = {1.0,1.0/3.0,1.0/6.0,1.0/9.0,1.0/12.0};

// precisione f-stop
float precision = precision_list[0];
float last_precision = -1.0;

// pushbutton 1 last read
unsigned long lastread1 = 0;

// pushbutton 2 last read
unsigned long lastread2 = 0;

// pushbutton start last read
unsigned long lastread3 = 0;

// istanza Rotary per encoder 1
Rotary rotary1 = Rotary(DT, CLK);

// encoder 2
Rotary rotary2 = Rotary(DT2, CLK2);

LiquidCrystal_I2C lcd(0x27, 2, 1, 0, 4, 5, 6, 7, 3, POSITIVE); 

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2); 
  lcd.clear();
  lcd.setCursor(0, 0); 
  lcd.print("Timer"); 
  //lcd.setCursor( 0, 1 ); 
  //lcd.print(">16x2 & FC-113!<");
  lcd.setBacklight(HIGH);
  // attivo gli interrupt per l'encoder 1
  attachInterrupt(0, rotate1, CHANGE);
  attachInterrupt(1, rotate1, CHANGE);
  
  // attivo la resistenza di pullup sui
  // pushbutton
  pinMode(pushButton1, INPUT);
  digitalWrite(pushButton1, HIGH);
  pinMode(pushButton2, INPUT);
  digitalWrite(pushButton2, HIGH);
  pinMode(startButton, INPUT_PULLUP);
}

void loop() {
  // lettura bottone encoder 1
  int reading1 = digitalRead(pushButton1);
  if (reading1 == LOW){
    // debouncing
    if ((millis() - lastread1) > 250){
      Serial.println("button1");
      lastread1 = millis();
    }
  }
  // lettura bottone encoder 2
  int reading2 = digitalRead(pushButton2);
  if (reading2 == LOW){
    // debouncing
    if ((millis() - lastread2) > 250){
      Serial.println("button2");
      lastread2 = millis();
    }
  }
  // lettura bottone start
  int reading3 = digitalRead(startButton);
  if (reading3 == LOW){
    // debouncing
    if ((millis() - lastread3) > 250){
      Serial.println("button3");
      if (! running) {
        set_timer();
        lastread3 = millis();
      }
    }
  }
  rotate2();
  countdown(); 
  if ((counter != last_counter) | (precision != last_precision)) { 
    Serial.println(counter);
    Serial.println(precision);
    lcd.clear();
    lcd.setCursor(0, 0); 
    lcd.print("Secondi ");
    lcd.print(counter); 
    lcd.setCursor( 0, 1 ); 
    lcd.print("Precisione ");
    lcd.print(precision);
    last_counter = counter;
    last_precision = precision;
  }
}

void set_timer() {
  timec = counter*10;
  //Serial.println(timec);
  running = true;
  Serial.println("Starting timer");
  last_time = millis();
  digitalWrite(led, HIGH);
  Serial.println(last_time);
}

void countdown() {
  unsigned int current_time = millis();
  if (running && timec > 0 && ((current_time - last_time >= 100))) {
    last_time = current_time;
    timec--;    
  }else if (running && timec == 0) {
    Serial.println(last_time);
    digitalWrite(led, LOW);
    Serial.println("END");
    tone(buzzer, 1760, 50);
    running = false;
  }
}

// rotate is called anytime the rotary inputs change state.
void rotate1() {
  unsigned char result = rotary1.process();
  if (result == DIR_CW) {
    //counter++;
    counter = counter*pow(2,precision);
    //Serial.println(precision);
    //Serial.println(counter);
  } else if (result == DIR_CCW) {
    //counter--;
    counter = counter/pow(2,precision);
    if (counter < 1) {
      counter = 1;
    }
    //Serial.println(counter);
  }
}

void rotate2(){
  unsigned char result = rotary2.process();
  if (result == DIR_CW) {
    counter2++;
    if (counter2 > 4) {
      counter2 = 4;
    }
    //Serial.println(counter2);
  } else if (result == DIR_CCW) {
    counter2--;
    if (counter2 < 0) {
      counter2 = 0;
    }
    //Serial.println(counter2);
  }  
  precision = precision_list[counter2];
  //Serial.println(precision);
}
