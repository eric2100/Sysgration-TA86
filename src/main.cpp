#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
Preferences prefs;
struct Report {uint32_t boot,sec,count;int rssi;char data[37];};
Report reports[4];
#if __has_include("vehicle.local.h")
#include "vehicle.local.h"
#else
// Synthetic IDs. Replace using a private header before flashing.
static const char* ids[]={"1A001","1A002","1A003","1A004"};
#endif
static_assert(sizeof(ids)/sizeof(ids[0])==4,"Provide four IDs");
portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
uint32_t boot,packets,family,matched,framed;
class Listener:public NimBLEAdvertisedDeviceCallbacks {
 void onResult(NimBLEAdvertisedDevice* dev) override {
  auto p=dev->getPayload();size_t n=dev->getPayloadLength();
  // Match manufacturer AD type + Apple iBeacon header + complete observed UUID.
  // Retain the last 18 original bytes in the existing NVS record.
  static const uint8_t signature[]={0x1a,0xff,0x4c,0,2,0x15,0xb5,0x4a,0xdc,0,0x67,0xf9,0x11,0xd9,0x96,0x69,8,0,0x20,0x0c,0x9a,0x66};
  bool familyHit=false,idHit=false;
  int wheel=-1;size_t offset=0;
  for(size_t j=0;j+4<=n;j++){
   bool prefix=!memcmp(p+j,"8A0F",4);
   if(prefix||!memcmp(p+j,"\x58\x8a\x0a\x14",4))familyHit=true;
   for(int i=0;i<4;i++){
    if(!memcmp(p+j,ids[i]+1,4))idHit=true;
    if(prefix&&j>=4&&!memcmp(p+j-4,"\x58\x8a\x0a\x14",4)&&j+18<=n&&!memcmp(p+j+4,ids[i]+1,4)){wheel=i;offset=j;}
   }
  }
  for(size_t j=0;j+27<=n;){
   if(!memcmp(p+j,signature,sizeof(signature))){
    familyHit=true;
    char id[5];snprintf(id,sizeof(id),"%02X%02X",p[j+22],p[j+23]);
    for(int i=0;i<4;i++)if(!memcmp(id,ids[i]+1,4)){
     idHit=true;wheel=i;offset=j+9;
    }
   }
   j+=1+p[j];
  }
  portENTER_CRITICAL(&mux);packets++;
  if(familyHit)family++;
  if(idHit)matched++;
  if(wheel>=0)framed++;
  portEXIT_CRITICAL(&mux);
  if(wheel<0)return;
  Report r={boot,millis()/1000,0,dev->getRSSI(),{}};
  for(int k=0;k<18;k++)snprintf(r.data+2*k,3,"%02X",p[offset+k]);
  portENTER_CRITICAL(&mux);r.count=reports[wheel].count+1;reports[wheel]=r;portEXIT_CRITICAL(&mux);
 }
} listener;
void show(const char* type,int i,Report r){
 Serial.printf("%s,%s,%lu,%lu,%lu,%d,%.36s\n",type,ids[i],(unsigned long)r.boot,(unsigned long)r.sec,(unsigned long)r.count,r.rssi,r.data);
}
void setup(){
 Serial.begin(115200);
 for(int i=0;i<4;i++){
  bool valid=strlen(ids[i])==5 && ids[i][0]=='1' && strspn(ids[i],"0123456789ABCDEF")==5;
  for(int j=0;j<i;j++)if(!strcmp(ids[i],ids[j]))valid=false;
  if(!valid)while(true){Serial.println("Invalid or duplicate ID");delay(2000);}
 }
 if(!prefs.begin("roverc3",false)){while(true){Serial.println("Storage error");delay(2000);}}
 boot=prefs.getUInt("boot",0)+1;prefs.putUInt("boot",boot);
 NimBLEDevice::init("");
 auto s=NimBLEDevice::getScan();
 s->setAdvertisedDeviceCallbacks(&listener,true);s->setActiveScan(false);
 s->setMaxResults(0);s->setInterval(100);s->setWindow(95);
}
void loop(){
 auto s=NimBLEDevice::getScan();
 if(!s->isScanning() && !s->start(0,nullptr,false))Serial.println("Scan failed");
 static uint32_t last[4]={},saved[4]={},written[4]={},retry[4]={};
 uint32_t now=millis()/1000;
 bool history=Serial.read()=='h';
 Report snap[4];
 portENTER_CRITICAL(&mux);memcpy(snap,reports,sizeof(snap));uint32_t total=packets,h=family,m=matched,f=framed;portEXIT_CRITICAL(&mux);
 Serial.printf("ROVER1,%lu,%lu,%lu\n",(unsigned long)boot,(unsigned long)(millis()/1000),(unsigned long)total);
 Serial.printf("DIAG,%lu,%lu,%lu,%lu\n",(unsigned long)boot,(unsigned long)h,(unsigned long)m,(unsigned long)f);
 for(int i=0;i<4;i++){
  Report r=snap[i];
  if(history)Serial.printf("PROFILE,%d,%s,%lu\n",i,ids[i],(unsigned long)boot);
  if(history && prefs.isKey(ids[i]) && prefs.getBytesLength(ids[i])==sizeof(r)){Report old{};prefs.getBytes(ids[i],&old,sizeof(old));show("HISTORY",i,old);}
  if(!r.count)continue;
  show(last[i]==r.count?"CACHE":"RX",i,r);
  if(written[i]!=r.count && now>=retry[i] && (!written[i] || now-saved[i]>=30)){
   if(prefs.putBytes(ids[i],&r,sizeof(r))==sizeof(r)){
    written[i]=r.count;saved[i]=now;show("SAVED",i,r);
   }else{
    retry[i]=now+10;Serial.printf("SAVE_ERROR,%s\n",ids[i]);
   }
  }
  last[i]=r.count;
 }
 delay(1000);
}
