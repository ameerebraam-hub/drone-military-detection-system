// Arduino UNO R3 - sensing, state logic and local alerts
#include <Servo.h>
#include <SoftwareSerial.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// ---- Pins ----
const byte TRIG=2, ECHO=3, IR_PIN=4, VIB_PIN=5, SERVO_PIN=6, BUZZER=7;
const byte TFT_RST=8, TFT_DC=9, TFT_CS=10;   // MOSI=11, SCK=13
const byte SOUND_PIN=A0, LDR_PIN=A1, ESP_RX=A2, ESP_TX=A3;

// ---- Calibration (tune on the bench) ----
const int  NEAR_CM=30;
const int  SOUND_DELTA=120;
const int  LDR_BROKEN_BELOW=400;          // laser blocked = darker
const byte IR_BROKEN_LEVEL=LOW;
const byte VIB_ACTIVE_LEVEL=HIGH;
const unsigned long HOLD_MS=3000;         // trigger stays active / combine window
const unsigned long DEBOUNCE_MS=50;
const unsigned long SEND_MS=16000;

Servo servo;
SoftwareSerial esp(ESP_RX, ESP_TX);
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

const byte ANGLES[3]={45,90,135};
byte angleIdx=0, hits[3]={0,0,0};
int distanceCm=-1, soundLevel=0, soundBase=0, ldrValue=0;

enum {PROX, SND, IR, VIB, LASER, N};
unsigned long lastSeen[N]; bool seen[N];
unsigned long irSince=0, laserSince=0, tServo=0, tSend=0, tDraw=0;
byte state=0, shown=255;
bool latchIr=false, latchVib=false; byte latchState=0;

void mark(byte i){ lastSeen[i]=millis(); seen[i]=true; }
bool active(byte i){ return seen[i] && millis()-lastSeen[i]<HOLD_MS; }

int ping(){
  digitalWrite(TRIG,LOW); delayMicroseconds(2);
  digitalWrite(TRIG,HIGH); delayMicroseconds(10);
  digitalWrite(TRIG,LOW);
  unsigned long us=pulseIn(ECHO,HIGH,25000UL);
  int cm=us*0.0343/2;
  return (cm<2||cm>400)?-1:cm;
}
int median3(){
  int a=ping(); delay(10); int b=ping(); delay(10); int c=ping();
  return max(min(a,b), min(max(a,b),c));
}

void setup(){
  pinMode(TRIG,OUTPUT); pinMode(ECHO,INPUT);
  pinMode(IR_PIN,INPUT_PULLUP); pinMode(VIB_PIN,INPUT);
  pinMode(BUZZER,OUTPUT);
  esp.begin(9600);
  servo.attach(SERVO_PIN); servo.write(ANGLES[0]);
  tft.initR(INITR_BLACKTAB); tft.setRotation(1); tft.fillScreen(ST77XX_BLACK);
  long sum=0; for(byte i=0;i<50;i++){ sum+=analogRead(SOUND_PIN); delay(10); }
  soundBase=sum/50;                        // keep quiet during start-up
}

void readSensors(){
  unsigned long now=millis();

  if(digitalRead(IR_PIN)==IR_BROKEN_LEVEL){
    if(!irSince) irSince=now;
    if(now-irSince>=DEBOUNCE_MS){ mark(IR); latchIr=true; }
  } else irSince=0;

  if(digitalRead(VIB_PIN)==VIB_ACTIVE_LEVEL){ mark(VIB); latchVib=true; }

  ldrValue=analogRead(LDR_PIN);
  if(ldrValue<LDR_BROKEN_BELOW){
    if(!laserSince) laserSince=now;
    if(now-laserSince>=DEBOUNCE_MS) mark(LASER);
  } else laserSince=0;

  soundLevel=abs(analogRead(SOUND_PIN)-soundBase);
  if(soundLevel>SOUND_DELTA) mark(SND);

  if(now-tServo>=400){                     // servo has settled: measure, then move
    tServo=now;
    distanceCm=median3();
    if(distanceCm>0 && distanceCm<=NEAR_CM){ if(hits[angleIdx]<2) hits[angleIdx]++; }
    else hits[angleIdx]=0;
    if(hits[angleIdx]>=2) mark(PROX);
    angleIdx=(angleIdx+1)%3;
    servo.write(ANGLES[angleIdx]);
  }
}

void updateState(){
  byte count=0; for(byte i=0;i<N;i++) if(active(i)) count++;
  state = (active(IR)||count>=2) ? 2 : (count==1 ? 1 : 0);
  if(state>latchState) latchState=state;
}

void buzz(){
  bool on = state==2 || (state==1 && (millis()/250)%2==0);
  digitalWrite(BUZZER,on);
}

void draw(){
  if(state!=shown){
    shown=state;
    uint16_t c = state==2?ST77XX_RED : state==1?ST77XX_ORANGE : ST77XX_GREEN;
    tft.fillRect(0,0,160,34,c);
    tft.setTextSize(3); tft.setTextColor(ST77XX_WHITE); tft.setCursor(8,6);
    tft.print(state==2?F("ALERT"):state==1?F("WARNING"):F("NORMAL"));
  }
  if(millis()-tDraw<500) return;
  tDraw=millis();
  tft.setTextSize(1); tft.setTextColor(ST77XX_WHITE,ST77XX_BLACK);
  tft.setCursor(4,44);  tft.print(F("Dist: ")); tft.print(distanceCm); tft.print(F(" cm   "));
  tft.setCursor(4,58);  tft.print(F("Sound: ")); tft.print(soundLevel); tft.print(F("   "));
  tft.setCursor(4,72);  tft.print(F("Light: ")); tft.print(ldrValue); tft.print(F("   "));
  const char* names[N]={"PROX ","SOUND ","IR ","VIB ","LASER "};
  tft.setCursor(4,92);
  for(byte i=0;i<N;i++) if(active(i)) tft.print(names[i]);
  tft.print(F("                        "));
}

void sendRecord(){
  if(millis()-tSend<SEND_MS) return;
  tSend=millis();
  // distance,sound,ir,vibration,ldr,state
  esp.print(distanceCm); esp.print(',');
  esp.print(soundLevel); esp.print(',');
  esp.print(latchIr);    esp.print(',');
  esp.print(latchVib);   esp.print(',');
  esp.print(ldrValue);   esp.print(',');
  esp.println(latchState);
  latchIr=latchVib=false; latchState=state;
}

void loop(){
  readSensors();
  updateState();
  buzz();
  draw();
  sendRecord();
}
