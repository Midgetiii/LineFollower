#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>
#include "BleUart.h"

namespace {
const char* SERVICE_UUID="6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
const char* RX_UUID     ="6E400002-B5A3-F393-E0A9-E50E24DCCA9E";   // telefoon -> robot
const char* TX_UUID     ="6E400003-B5A3-F393-E0A9-E50E24DCCA9E";   // robot -> telefoon
constexpr size_t CHUNK=20;            // past altijd in één BLE-pakket (standaard MTU)
constexpr size_t TX_MAX=1024;         // te veel uitvoer wordt weggegooid in plaats van geheugen op te eten
constexpr unsigned long TX_INTERVAL_MS=5;

BLECharacteristic* tx=nullptr;
volatile bool isConnected=false;
QueueHandle_t rxQueue=nullptr;        // de BLE-callback draait in een andere taak: tekens via een queue doorgeven
String txBuf, rxLine;
unsigned long lastTx=0;

class ServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer*) override { isConnected=true; }
    void onDisconnect(BLEServer* s) override { isConnected=false; s->startAdvertising(); }
};
class RxCallbacks : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* c) override {
        std::string v=c->getValue();
        for(char ch:v) xQueueSend(rxQueue,&ch,0);
    }
};
}

namespace BleUart {

void begin(const char* name){
    rxQueue=xQueueCreate(256,sizeof(char));
    BLEDevice::init(name);
    BLEServer* server=BLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks());
    BLEService* service=server->createService(SERVICE_UUID);
    tx=service->createCharacteristic(TX_UUID,BLECharacteristic::PROPERTY_NOTIFY);
    tx->addDescriptor(new BLE2902());
    BLECharacteristic* rx=service->createCharacteristic(RX_UUID,
        BLECharacteristic::PROPERTY_WRITE|BLECharacteristic::PROPERTY_WRITE_NR);
    rx->setCallbacks(new RxCallbacks());
    service->start();
    BLEAdvertising* adv=BLEDevice::getAdvertising();
    adv->addServiceUUID(SERVICE_UUID);
    adv->setScanResponse(true);
    BLEDevice::startAdvertising();
}

bool connected(){ return isConnected; }

void write(const uint8_t* data,size_t len){
    if(!isConnected){ txBuf=""; return; }
    if(txBuf.length()+len>TX_MAX) return;
    for(size_t i=0;i<len;i++) txBuf+=(char)data[i];
}

void loop(){
    if(!isConnected || txBuf.length()==0 || millis()-lastTx<TX_INTERVAL_MS) return;
    lastTx=millis();
    size_t n=min(CHUNK,(size_t)txBuf.length());
    tx->setValue((uint8_t*)txBuf.c_str(),n);
    tx->notify();
    txBuf.remove(0,n);
}

bool readLine(String& line){
    char ch;
    while(rxQueue && xQueueReceive(rxQueue,&ch,0)==pdTRUE){
        if(ch=='\n'||ch=='\r'){
            if(rxLine.length()){ line=rxLine; rxLine=""; return true; }
        } else if(rxLine.length()<120) rxLine+=ch;
    }
    return false;
}

}
