

#include <Arduino.h>
#include <ISB.h>
#include <BaroSensor.h>      // Cadson
#include <SPI.h>             // Cadson
#include <Wire.h>
#include <SpiRam_Extended.h>
#include <MAX5419.h>         //  Digital potentiometer
#include <avr/wdt.h>         //  Arduno watchdog
MAX5419  D2(0x28);           //  Digital potentiometer

const  uint8_t pin_RAM_SS_PIN   = 10;   //??????????????????????
SpiRAM SpiRam(SPI_CLOCK_DIV4, pin_RAM_SS_PIN, CHIP_23LC1024);

//----------------------------------------------------------------
ISB::ISB(){ }  // Constructor
//----------------------------------------------------------------
void ISB::setup(bool enablewatchDog){
  //set up I/O:s
  pinMode(     pin_POWER_GOOD,   OUTPUT);
  digitalWrite(pin_POWER_GOOD,   LOW   );

  pinMode(     pin_BAR_POT_PWRM_RS232_pwr, OUTPUT);
  digitalWrite(pin_BAR_POT_PWRM_RS232_pwr, HIGH  );

  pinMode(     pin_RS232_485_SELECT, OUTPUT);
  digitalWrite(pin_RS232_485_SELECT, LOW   );

  pinMode(     pin_SLEWR_485, OUTPUT);
  digitalWrite(pin_SLEWR_485, LOW   );

  pinMode(     pin_RS485DE, OUTPUT);
  digitalWrite(pin_RS485DE, LOW   );

  pinMode(     pin_RX_SLEW, INPUT);

  pinMode(     pin_Vref_Enbl, OUTPUT);
  digitalWrite(pin_Vref_Enbl, LOW   );

  pinMode(     pin_VOL_OUT_enbl, OUTPUT);         // Voltage out
  digitalWrite(pin_VOL_OUT_enbl, LOW   );         // Voltage out

  setVoltage(0.0);                                // Is this smart?
  temp         = getTemp();
  baro_hPa     = getBaro();
  energy       = 0.0;
  energy_L     = 0.0;
  loop_counter = 0;
  lastUpdate_energy   = micros(); // MilliSeconds
  lastUpdate_pressure = millis(); // MicroSeconds
  lastUpdate_temp     = millis(); // MilliSeconds

  RGB[0]=0;RGB[1]=0;RGB[2]=0;
  init_LED();

  if (enablewatchDog) {
    setupWatchDog();
  }
}
//----------------------------------------------------------------
void ISB::update(){
  wdt_reset(); //Reset Watchdog timer
  
  // Do not do this too often, it slows down everything since Captain needs to wait for reply...
	if (millis() - lastUpdate_temp > 5000) {  // Pretty seldom
    temp.value = getTemp();
    temp.ts = msyTime::getTimeStamp();
    lastUpdate_temp = millis();
    return; //just one update each loop
  }
	if (millis() - lastUpdate_pressure > 10000) { // Pretty seldom
    baro_hPa.value = getBaro();
    baro_hPa.ts = msyTime::getTimeStamp();
    lastUpdate_pressure = millis();
    return; //just one update each loop
  }
	if ((micros()-lastUpdate_energy)>500000){
	  voltage.value = getVoltage(); voltage.ts = msyTime::getTimeStamp();
	  current.value = getCurrent(); current.ts = msyTime::getTimeStamp();
	  integrateEnergy(voltage.value * current.value *(float)(micros()-lastUpdate_energy)/1000000);
	  lastUpdate_energy    = micros();
    return; //just one update each loop
	}
	if ((++loop_counter %1000)==0) {
      set_LED_on_off(!LED_on_off);if (LED_on_off==false){set_LED(0,1,0);};
     return; //just one update each loop
   }
  
  /* 
  // Do not do this too often, it slows down everything since Captain needs to wait for reply...
	loop_counter ++;
	if (millis() - lastUpdate_temp > 5000) {  // Pretty seldom
    temp = getTemp();;
    lastUpdate_temp = millis();
  }
	if (millis() - lastUpdate_pressure > 10000) { // Pretty seldom
    baro_hPa = getBaro();
    lastUpdate_pressure = millis();
  }
	if ((micros()-lastUpdate_energy)>500000){
	  voltage       = getVoltage();
	  current       = getCurrent();
	  integrateEnergy((float)voltage * (float)current *(float)(micros()-lastUpdate_energy)/1000000);
	  lastUpdate_energy    = micros();
	}
	if ((loop_counter %1000) ==0) { set_LED_on_off(!LED_on_off);if (LED_on_off==false){set_LED(0,1,0);}}
	//if ((loop_counter %5000) ==0){ set_LED(0,1,0);} // Back to green
  */
}
//----------------------------------------------------------------
float ISB::getVoltage(){
  Wire.beginTransmission(POWERADDR); //first get Input Voltage - 80V max
  Wire.write(0x1E);
  Wire.endTransmission(false);
  Wire.requestFrom(POWERADDR, 2, true);
  delay(1);
  byte ADCvinMSB = Wire.read();
  byte ADCvinLSB = Wire.read();
  unsigned int ADCvin = ((unsigned int)(ADCvinMSB) << 4) + ((ADCvinLSB >> 4) & 0x0F);//formats into 12bit integer
  float inputVoltage = ADCvin * 0.025+0.5; //25mV resolution
  return inputVoltage;
}
//------------------------------------------------------------------
void ISB::setVoltage(float V){
  // Sets voltage to peripheral devices
  V = abs(V);
  if (V>3.0){
    digitalWrite(pin_VOL_OUT_enbl, HIGH); // Enable output voltage
    voltage_setpoint = max(3.0,min(36.0,V*1.010));
    int CalV= 752.6608*pow(voltage_setpoint, -1.127);
    delay(10); // Really?
    Wire.begin();
    D2.write(CalV);
    Wire.end();
  } else{
     digitalWrite(pin_VOL_OUT_enbl, LOW); // Disable output voltage
  }
}
//----------------------------------------------------------------
float ISB::getTemp(){
  float temperature=0.0;
  BaroSensor.begin();
  temperature = BaroSensor.getTemperature(TempUnit::CELSIUS, BaroOversampleLevel::OSR_256);
  //temperature = BaroSensor.getTemperature();
  return temperature;
}
//------------------------------------------------------------------
float ISB::getBaro(){
  float bar=0.0;
  BaroSensor.begin();
  //bar = BaroSensor.getPressure();
  bar = BaroSensor.getPressure(BaroOversampleLevel::OSR_256);
  return bar;
}
//------------------------------------------------------------------
float ISB::getCurrent(){
  // Reads the power consuption in Amps
  Wire.beginTransmission(POWERADDR);  //get sense current
  Wire.write(0x14);
  Wire.endTransmission(false);
  Wire.requestFrom(POWERADDR, 2, true);
  delay(1);
  byte curSenseMSB = Wire.read();
  byte curSenseLSB = Wire.read();
  unsigned int ADCcur = ((unsigned int)(curSenseMSB) << 4) + ((curSenseLSB >> 4) & 0x0F); //12 bit format
  //gets voltage across, 100uV resolution, then this converts to voltage for each sense resistor
  float current_A = (ADCcur * 0.6)/1000;
  return current_A; // Amperes
}
//----------------------------------------------------------------
void ISB::LED_shutdown() {
  Wire.beginTransmission(NCP5623_ADDRESS);
  Wire.write(0b00000000);
  Wire.endTransmission();
}
//----------------------------------------------------------------
void ISB::set_LED_on_off(bool onoff) {
	// Sets max current 0-32  (Will draw lot of amps ;-)
	// https://www.onsemi.com/pub/Collateral/NCP5623-D.PDF
  LED_on_off = onoff;
  Wire.beginTransmission(NCP5623_ADDRESS);
  if (onoff){Wire.write(0b00100000 | 10);}else{Wire.write(0b00100000 | 0);}
  Wire.endTransmission();
}
//----------------------------------------------------------------
void ISB::set_LED(uint8_t R, uint8_t G, uint8_t B) {
  // Range 0-32. where 0=off and  32=full brightness
  Wire.beginTransmission(NCP5623_ADDRESS);
  if ((RGB[0] >= 0x00) && (RGB[0] <= 0x1F)) { Wire.write(0b01100000 | R); } // Red
  Wire.endTransmission();
  Wire.beginTransmission(NCP5623_ADDRESS);
  if ((RGB[1] >= 0x00) && (RGB[1] <= 0x1F)) { Wire.write(0b01000000 | G); } // Green
  Wire.endTransmission();
  Wire.beginTransmission(NCP5623_ADDRESS);
  if ((RGB[2] >= 0x00) && (RGB[2] <= 0x1F)) { Wire.write(0b10000000 | B); } // Blue
  Wire.endTransmission();
}
//----------------------------------------------------------------
void ISB::testRAM(void){
  char data_to_chip[17]   = "Testing 90123456";
  char data_from_chip[17] = "                ";
  int i = 0;
  SpiRam.write_stream(SPI_CLOCK_DIV4, data_to_chip, 16);   // Write some data to RAM
  delay(100);
  SpiRam.read_stream(SPI_CLOCK_DIV4, data_from_chip, 16); // Read it back to a different buffer

  // Write it to the serial port
  for (i = 0; i < 16; i++) {
    Serial.print(data_from_chip[i]);
  }
  Serial.print("\n");
  delay(1000);                  // wait for a second
}
//----------------------------------------------------------------
void ISB::init_LED(){
	set_LED(0,0,0);
	set_LED_on_off(true);
	set_LED(0,0,1);
}
//----------------------------------------------------------------
void ISB::integrateEnergy(float dE){
  energy_L =  energy_L + dE;
  if (energy_L>1.0){
	  energy.value   = energy.value + energy_L ; // [J] Fill the big bucket
    energy.ts = msyTime::getTimeStamp();
	  energy_L = 0.0;                // [J] Empty the small bucket
  }
}
//----------------------------------------------------------------
//float ISB::getEnergy(){
//  return energy + energy_L;
//}
//----------------------------------------------------------------
void ISB::setupWatchDog(void) {
// https://forum.arduino.cc/index.php?topic=63651.0
cli();
  wdt_reset();
  /*
  WDTCSR configuration:
  WDIE = 1: Interrupt Enable
  WDE = 1 :Reset Enable
  See table for time-out variations:
  WDP3 = 1 :For 8000ms Time-out
  WDP2 = 0 :For 8000ms Time-out
  WDP1 = 0 :For 8000ms Time-out
  WDP0 = 1 :For 8000ms Time-out
  */

  // Enter Watchdog Configuration mode:
  WDTCSR |= (1<<WDCE) | (1<<WDE);
  // Set Watchdog settings:
  WDTCSR = (0<<WDIE) | (1<<WDE) |(1<<WDP3) | (0<<WDP2) | (0<<WDP1) | (1<<WDP0);
  sei();
}
//----------------------------------------------------------------
ISR(WDT_vect)
{
  //Watchdog timeout.
  //TODO Write something someware to indicate the timeout.
}
