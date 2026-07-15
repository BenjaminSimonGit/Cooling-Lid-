//------------------------------------------------------------------
//
//  ISB-app for AHRS
//  v0.5
//------------------------------------------------------------------

#include "Arduino.h"
//
#include <ISB.h>              // Class  for the ISB hardware
  

//ISB id
ISB isb;                      // Object for the ISB hardware
uint32_t loopCounter;         // Just counts loops

// Fan
const uint8_t PWM_PIN = 9; // Pin for PWM control of fan
uint8_t dutyCycle; // Duty cycle for PWM (0-255)
  

bool power = false;
float voltage_setpoint = 3;

//----------------------------------------------------------------
void setup(){
  Serial.begin(115200);       // Master bus Baud rate
  loopCounter= 0;
  isb.setup(true);
  //isb.set_LED(1,0,0);isb.set_LED_on_off(true);
  //isb.setVoltage(3);

  pinMode(PWM_PIN, OUTPUT);
  delay(500);
}

//----------------------------------------------------------------
uint32_t t = 0;
void loop(){
  isb.update();         // RUN THIS EVERY ISB LOOP  ( for isb-maintainance   )


  dutyCycle = map(isb.temp.value, 25, 50, 0, 230); // Decide duty cycle according to temperature
  dutyCycle = min(230, dutyCycle); // Limit to 230 
  analogWrite(PWM_PIN, dutyCycle); // Send PWM with new duty cycle

  loopCounter ++;
  delayMicroseconds(1);    // wait a little

  if(millis() - t > 500) {
    t = millis();
    Serial.print("voltage:");
    Serial.print(isb.voltage.value);
    Serial.print(" pressure: ");
    Serial.print(isb.baro_hPa.value);
    Serial.print(" temp: ");
    Serial.print(isb.temp.value);
    Serial.println("");
    Serial.print(" duty cycle: ");
    Serial.print(dutyCycle);
    Serial.println("");
  }
}
