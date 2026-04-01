#include <Arduino.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>

HardwareSerial mySerial(1); // UART1 für ATmega

const char* ssid = "FRITZ!Box 7510 ZX";
const char* password = "52753871792371322280";
const char* websocket_host = "192.168.178.33";
const int websocket_port = 8070;
const String wemos_name = "Solar Cell Sensor";




uint8_t mosfet_pin1 = 0; 
uint8_t mosfet_pin2 = 6; 
uint8_t mosfet_pin3 = 7; 
uint8_t mosfet_pin4 = 8; 
uint8_t mosfet_pin5 = 9; 


void sendData(String input);



void setup() {

    Serial.begin(115200); // PC

    WiFi.begin(ssid, password);
    Serial.println("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWiFi connected");



    // RX, TX Pins frei wählbar!
    mySerial.begin(115200, SERIAL_8N1, 4, 5); 
    // RX = GPIO4, TX = GPIO5
    //pinMode(10, OUTPUT);  // interne LED als Ausgang
    pinMode(mosfet_pin1, OUTPUT);
    pinMode(mosfet_pin2, OUTPUT);
    pinMode(mosfet_pin3, OUTPUT);
    pinMode(mosfet_pin4, OUTPUT);
    pinMode(mosfet_pin5, OUTPUT);


    digitalWrite(mosfet_pin1, LOW);
    digitalWrite(mosfet_pin2, LOW);
    digitalWrite(mosfet_pin3, LOW);
    digitalWrite(mosfet_pin4, LOW);
    digitalWrite(mosfet_pin5, LOW);
    //digitalWrite(10, LOW);
    Serial.println("Bridge ready");
}

void loop() {
    // ATmega → PC
    digitalWrite(mosfet_pin1, HIGH);
    digitalWrite(mosfet_pin2, HIGH);
    digitalWrite(mosfet_pin3, HIGH);
    digitalWrite(mosfet_pin4, HIGH);
    digitalWrite(mosfet_pin5, HIGH);
    //delay(1000);
    if (mySerial.available()) {
        String line = mySerial.readStringUntil('\n');
        sendData(line);
        
  }
    digitalWrite(mosfet_pin1, LOW);
    digitalWrite(mosfet_pin2, LOW);
    digitalWrite(mosfet_pin3, LOW);
    digitalWrite(mosfet_pin4, LOW);
    digitalWrite(mosfet_pin5, LOW);

   //delay(1000);
}



void sendData(String input){




    int message_length = 6;
    String tokens[message_length];
    String columnnames[6] = {"Solar_Cell_Voltage", "Voltage_1", "Voltage_2", "Voltage_3", "Voltage_4", "Voltage_5"};
    int tokenCount = 0;
    int start = 0;
    int idx;

    StaticJsonDocument<200> doc;
    doc["ClientName"] = wemos_name;

    while ((idx = input.indexOf(',', start)) != -1 && tokenCount < message_length) {
            tokens[tokenCount++] = input.substring(start, idx);
            start = idx + 1;
        }
    if (start <= input.length() && tokenCount < message_length) {
        tokens[tokenCount++] = input.substring(start);
    }
    for(int i = 0; i < message_length; ++i){
        
        float voltage_divider = 1.0;
        if(i == 0){ voltage_divider = 0.2353; }
        float voltage = tokens[i].toFloat() / 1023.0 * 5.05 / voltage_divider;
        Serial.print(voltage);
        Serial.print(" V |");
             
        doc[columnnames[i]] = voltage;
        
    }
    Serial.print('\n');

    char buffer[256];
    size_t n = serializeJson(doc, buffer);
    WebSocketsClient webSocket;
    bool connected = false;
    bool sent = false;

    webSocket.onEvent([&](WStype_t type, uint8_t * payload, size_t length) {

        switch(type) {

        case WStype_DISCONNECTED:
            Serial.println("WebSocket disconnected");
            break;

        case WStype_CONNECTED:
            Serial.println("WebSocket connected");
            connected = true;
            //webSocket.sendTXT("Hallo vom ESP32-C2");
            break;

        case WStype_ERROR:
            Serial.println("WebSocket Error");
            break;

        default:
            break;
    }
    });


    webSocket.begin(websocket_host, websocket_port, "/");
    webSocket.setReconnectInterval(5000);
    unsigned long startTime = millis();
    
    while (millis() - startTime < 3000) {   // max 3 Sekunden warten
        webSocket.loop();

        if (connected && !sent) {
            webSocket.sendTXT(buffer, n);
            delay(200);
            sent = true;
        }

        if (sent) break;
    }
    
    webSocket.disconnect();
    Serial.println("Data sent.");
}


