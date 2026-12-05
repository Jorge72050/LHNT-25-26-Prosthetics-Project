#include <Arduino.h>
#include <NimBLEDevice.h>
#include "button.hpp"

// Set to the exact advertised name printed by the scanner.
#ifndef BAND_NAME
#define BAND_NAME "Mudra Link"
#endif
static NimBLEClient* client;
static QueueHandle_t edges;
static Button left;
static int previous=-1;
static volatile bool overflow=false;

// Electrical: replace these hooks with bounded, calibrated routines and
// initialize the driver in setup. Do not hold a DC motor at stall.
void closeFist(){ Serial.println("CLOSE"); }
void openHand(){ Serial.println("OPEN"); }
void stopDrive(){ Serial.println("STOP (link lost or queue full)"); }

static void report(NimBLERemoteCharacteristic*, uint8_t* data,size_t n,bool){
    if(left.bit/8>=n) return;
    int down=(data[left.bit/8]>>(left.bit%8))&1;
    if(down!=previous) {
        // Initial neutral is a baseline, not a request to move.
        if((previous!=-1 || down) && !xQueueSend(edges,&down,0)) overflow=true;
        previous=down;
    }
}
static bool subscribeMouse(){
    auto hid=client->getService("1812"); if(!hid) return false;
    auto mode=hid->getCharacteristic("2a4e");
    auto map=hid->getCharacteristic("2a4b");
    if(map){
        auto bytes=map->readValue();
        if(locateButton(bytes.data(),bytes.size(),left)){
            for(auto ch:hid->getCharacteristics(true)){
                if(ch->getUUID()!=NimBLEUUID("2a4d") || !ch->canNotify()) continue;
                auto ref=ch->getDescriptor(NimBLEUUID("2908")); if(!ref) continue;
                auto r=ref->readValue();
                if(r.size()==2 && r[0]==left.id && r[1]==1 && ch->subscribe(true,report))
                    return true;
            }
        }
    }
    // Standard boot mouse layout is defined only in boot protocol mode.
    auto boot=hid->getCharacteristic("2a33");
    uint8_t zero=0;
    if(!boot || !mode || !boot->canNotify() || !mode->writeValue(&zero,1,false)) return false;
    left={0,0};
    return boot->subscribe(true,report);
}
void setup(){
    Serial.begin(115200);
    edges=xQueueCreate(32,sizeof(int)); configASSERT(edges);
    NimBLEDevice::init("LHNT hand");
    NimBLEDevice::setSecurityAuth(true,false,false);
    NimBLEDevice::getScan()->setActiveScan(true);
    client=NimBLEDevice::createClient();
}
void loop(){
    auto scan=NimBLEDevice::getScan();
    auto results=scan->getResults(3500);
    for(auto dev:results){
        if(!dev->haveName()) continue;
        Serial.printf("Found: %s\n",dev->getName().c_str());
        if(dev->getName()!=BAND_NAME) continue;
        if(!client->connect(dev)) break;
        previous=-1; overflow=false; xQueueReset(edges);
        if(client->secureConnection() && subscribeMouse()){
            Serial.println("Mouse ready: pinch, hold, release");
            while(client->isConnected() && !overflow){
                int down;
                if(xQueueReceive(edges,&down,pdMS_TO_TICKS(20)) && client->isConnected() && !overflow){
                    if(down) closeFist(); else openHand();
                }
            }
            stopDrive();
        }else Serial.println("Pairing or standard HID mouse subscription failed");
        if(client->isConnected()) client->disconnect();
        while(client->isConnected()) delay(10);
        break;
    }
    scan->clearResults(); delay(500);
}
