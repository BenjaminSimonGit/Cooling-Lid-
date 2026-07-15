

/*------------------------------------------------------------------------------------
  Intelligent Sensor Bridge, ISB



  Jakob Kuttenkeuler
  v 0.5. Jan 2018
------------------------------------------------------------------------------------*/
#ifndef ISB_h
#define ISB_h
#include "Arduino.h"
#include <msyTime.h>


//----------------------------------------------------------------
class ISB{

public:
  ISB();
  void  setup(bool enablewatchDog=true);           // Initializes the pins etc
  void  update();                                  // Do some energy integration etc (every loop)
  void  setVoltage(float V);                       // Set the sensor-voltage
  void  set_LED(uint8_t R, uint8_t G, uint8_t B);  // Sets the LED to the RGB value
  void  set_LED_on_off(bool onoff);                //
  void  testRAM(void)	;                            //
  float getEnergy();

  // Settings for the ISB internal-sensors
  #define POWERADDR B1100111                        //Table 1 both LOW (7bit address)
  #define NCP5623_ADDRESS 0x38                      // For RGB LED driver

  const  uint8_t pin_POWER_GOOD             = A0;   // 14 NOT USED YET!
  const  uint8_t pin_BAR_POT_PWRM_RS232_pwr = A1;   // 15 POWER TO DEVICES ON BOARD
  const  uint8_t pin_RS232_485_SELECT       = A2;   // 16 LOW FOR 232 AND HIGH FOR 485 OUT
  const  uint8_t pin_SLEWR_485              = A3;   // 17 OR SLEEP TO AVOID LISTENING TO 2Mbit
  const  uint8_t pin_RS485DE                =  3;   // DRIVER ENABLE
  const  uint8_t pin_RX_SLEW                =  4;   // CDONT TOUCH! :)
  const  uint8_t pin_Vref_Enbl              =  7;   // ADC PRECISION VREF
  const  uint8_t pin_VOL_OUT_enbl           =  8;   // OUTPUT VOLTAGE ENABLE

  /*
  // Some variables for ISB-states
  uint8_t RGB[3]    ;
  float voltage  = 0.0;                             // System voltage fed to ISB
  float current  = 0.0;                             // Current fed to ISB [Amp]
  float energy   = 0.0;                             // [J] Large Energy consumption bucket
  float energy_L = 0.0;                             // [J] Small Energy consumption bucket
  float temp     = 0.0;                             // ISB temp measured in barometer [°C]
  float baro_hPa = 0.0;                             // Barometric pressure [hPA]
  unsigned long lastUpdate_energy;                  //
  unsigned long lastUpdate_pressure;                //
  unsigned long lastUpdate_temp;                    //
  unsigned long loop_counter;*/
  // Some variables for ISB-states
  uint8_t RGB[3] = {0,1,0};                         // default LED colors
  TimestampedValue<float>  voltage  = 0.0;          // System voltage fed to ISB
  TimestampedValue<float>  current  = 0.0;          // Current fed to ISB [Amp]
  TimestampedValue<float>  energy   = 0.0;          // [J] Large Energy consumption bucket
  float energy_L = 0.0;                             // [J] Small Energy consumption bucket
  TimestampedValue<float>  temp     = 0.0;          // ISB temp measured in barometer [°C]
  TimestampedValue<float>  baro_hPa = 0.0;          // Barometric pressure [hPA]
  unsigned long lastUpdate_energy;                  //
  unsigned long lastUpdate_pressure;                //
  unsigned long lastUpdate_temp;                    //
  unsigned long loop_counter;
  float         voltage_setpoint=0.0;
  bool          LED_on_off=true;

  const  uint8_t red   = 0b00000001;
  const  uint8_t green = 0b00000010;
  const  uint8_t blue  = 0b00000100;

private:
  // These are private since they are updated in the update function
  float getVoltage();            // Reads the supplied voltage
  float getTemp();               // Deg C
  float getBaro();               // HPa
  float getCurrent();            // Ampere
  void  LED_shutdown();
  void  init_LED();
  void  integrateEnergy(float dE);
  void  setupWatchDog();           //Setup the watchdog


};
//----------------------------------------------------------------
#endif
