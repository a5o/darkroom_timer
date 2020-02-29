#include <Rotary.h>

// input pins rotary encoder 1
int DT = 2;
int CLK = 3;
int pushButton1 = 4;

// timer counter
float counter = 1;
unsigned long last_time = 0;
int timec = 0;
bool running = false;

// pushbutton 1 last read
unsigned long lastread = 0;

// precisione f-stop
float precision = 1.0/3.0;

// istanza Rotary per encoder 1
Rotary rotary1 = Rotary(DT, CLK);

void setup() {
  Serial.begin(9600);
  attachInterrupt(0, rotate1, CHANGE);
  attachInterrupt(1, rotate1, CHANGE);
  // attivo la resistenza di pullup sul
  // pushbutton dell'encoder 1
  pinMode(pushButton1, INPUT);
  digitalWrite(pushButton1, HIGH);
}

void loop() {
  // put your main code here, to run repeatedly:
  int reading = digitalRead(pushButton1);
  if (reading == LOW){
    // debouncing
    if ((millis() - lastread) > 50){
      if (! running) {
        set_timer();
        lastread = millis();
      }
    }
  }
  countdown(); 
}

void set_timer() {
  timec = counter*10;
  //Serial.println(timec);
  running = true;
  Serial.println("Starting timer");
  last_time = millis();
  Serial.println(last_time);
}

void countdown() {
  unsigned int current_time = millis();
  if (running && timec > 0 && ((current_time - last_time >= 100))) {
    last_time = current_time;
    timec--;    
  }else if (running && timec == 0) {
    Serial.println(last_time);
    Serial.println("END");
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
    Serial.println(counter);
  } else if (result == DIR_CCW) {
    //counter--;
    counter = counter/pow(2,precision);
    if (counter < 1) {
      counter = 1;
    }
    Serial.println(counter);
  }
}
