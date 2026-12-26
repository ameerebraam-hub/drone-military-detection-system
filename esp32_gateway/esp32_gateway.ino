// ESP32 - receives records from the UNO and uploads them to ThingSpeak
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "secrets.h"

const int RX2_PIN=16;              // from UNO A3 through the level shifter
unsigned long lastTry=0, lastUpload=0;
String line;

void upload(const String& rec){
  int d,s,ir,vib,ldr,st;
  if(sscanf(rec.c_str(),"%d,%d,%d,%d,%d,%d",&d,&s,&ir,&vib,&ldr,&st)!=6) return;
  if(WiFi.status()!=WL_CONNECTED || millis()-lastUpload<15000) return;

  String url="https://api.thingspeak.com/update?api_key="+String(TS_WRITE_KEY);
  if(d>=0) url+="&field1="+String(d);
  url+="&field2="+String(s)+"&field3="+String(ir)+"&field4="+String(vib)
      +"&field5="+String(ldr)+"&field6="+String(st);

  WiFiClientSecure client;
  client.setInsecure();            // prototype only: certificate is not verified
  HTTPClient http;
  http.begin(client,url);
  int code=http.GET();
  Serial.printf("Upload HTTP %d\n",code);
  http.end();
  lastUpload=millis();
}

void setup(){
  Serial.begin(115200);
  Serial2.begin(9600,SERIAL_8N1,RX2_PIN,-1);
  WiFi.begin(WIFI_SSID,WIFI_PASS);
}

void loop(){
  if(WiFi.status()!=WL_CONNECTED && millis()-lastTry>10000){
    lastTry=millis(); WiFi.disconnect(); WiFi.begin(WIFI_SSID,WIFI_PASS);
  }
  while(Serial2.available()){
    char c=Serial2.read();
    if(c=='\n'){ upload(line); line=""; }
    else if(line.length()<60) line+=c;
  }
}
