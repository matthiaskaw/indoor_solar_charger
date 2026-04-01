#include <Arduino.h>
#include <SPI.h>


// PIN LAYOUT
//  PD2 ->  10  ->  adc1
//  PD3 ->  11  ->  adc2
//  PD4 ->  12  ->  adc3
//  PB6 ->  6   ->  adc4
//  PB7 ->  7   ->  adc5
//  PD5 ->  13
//  PD6 ->  14
//  PD7 ->  15
unsigned long acquisition_rate = 10000-1000;
static SPISettings mcpSettings(1000000, MSBFIRST, SPI_MODE0);
const uint8_t adc_cs_pins[] = {5, 6,  7, 3, 2};
//const uint8_t adc_cs_pins[] = {2, 3,  6, 7 , 5};
const uint8_t ledPin = 8;
const uint8_t adc0Pin = A0;

uint16_t readADC(uint8_t pin_number);

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(8,OUTPUT);
  digitalWrite(ledPin, LOW);
  for( uint8_t i = 0; i < 5; ++i){
    digitalWrite(ledPin, HIGH);
    delay(10);
    pinMode(adc_cs_pins[i], OUTPUT);
    digitalWrite(adc_cs_pins[i], HIGH);
    digitalWrite(ledPin, LOW);
    delay(10);

  }

  SPI.begin();
  // SPI.setClockDivider(SPI_CLOCK_DIV4); // ~1 MHz bei 16 MHz CPU
  // SPI.setDataMode(SPI_MODE0);
}

void loop() {
      // Sende nur einen Teststring

    digitalWrite(8, HIGH);
    delay(1000);
    String message = "";
    uint16_t adc_val = analogRead(adc0Pin);
    Serial.print(adc_val);
    Serial.print(",");

    for( uint8_t i = 0; i < 5; ++i){
  
        uint16_t val = readADC(adc_cs_pins[i]);
        Serial.print(val);

        if(i < 4){
          Serial.print(",");
        }

    }

    Serial.print('\n');
    //  uint16_t val = readADC(adc_cs_pins[0]); 
    // val = 500;
    // uint8_t highByte = (val >> 8) & 0xFF;
    // uint8_t lowByte  = val & 0xFF;

    // Serial.write(highByte);
    // Serial.write(lowByte);
    // Serial.flush();

    
    digitalWrite(8, LOW);

    delay(acquisition_rate);

}


uint16_t readADC(uint8_t pin_number){


  SPI.beginTransaction(mcpSettings);  // Add this

  digitalWrite(pin_number, LOW);
    
  delayMicroseconds(1);

  uint8_t highByte = SPI.transfer(0x00);
  uint8_t lowByte  = SPI.transfer(0x00);
  
  digitalWrite(pin_number, HIGH);
  delayMicroseconds(1);

    SPI.endTransaction();  // Add this


  // MCP3001 liefert:
  // null bit + null bit + 10 bit daten
  uint16_t value = ((highByte & 0x1F) << 5) | (lowByte >> 3);

  return value;
}