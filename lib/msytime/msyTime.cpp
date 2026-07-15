#include "msyTime.h"
#include <Arduino.h>
#include <TimeLib.h>


//static stuff
volatile uint32_t msyTime::lastMicros = 0;
volatile uint32_t msyTime::overrun_counter = 0;
volatile uint64_t msyTime::micros_offset = 0;

timestamp msyTime::getTimeStamp() {
    update();
    uint32_t us = micros();
    if(us < 5) {update(); us = micros();} //probably just rolled over
    timestamp t = (((uint64_t) overrun_counter) << 32) + us;
    t+= micros_offset;
    return t;
}

int32_t msyTime::setTime(timestamp newTime) {
    uint64_t offset_before = micros_offset;
    micros_offset = newTime - micros();
    overrun_counter = 0;
    update();
    return offset_before - micros_offset;
}

void msyTime::update() {
    uint32_t now = micros();
    if(lastMicros > now && (lastMicros - now) > 0xFFFFFF) {
        overrun_counter +=1;
        /*
        Serial.println("Micros overrun: ");
        Serial.print("now  : "); Serial.println(now); 
        Serial.print("Before:"); Serial.println(lastMicros); 
        Serial.print("Overrun_counter: "); Serial.println(overrun_counter);
        */
    }
    lastMicros = now;
}

void msyTime::writeDEC(timestamp ts, Stream* stream) {
    uint64_t num = ts;
    char rev[128];
    char revrev[128];
    char *p = rev+1;

    while (num > 0) {
    *p++ = '0' + ( num % 10);
    num/= 10;
    }
    p--;
    /*Print the number which is now in reverse*/
    char* p2 = &revrev[0];
    while (p > rev) {
    *p2 = (*p--);
    p2++;
    }
    revrev[p2 - revrev] = 0; //end the string
    stream->write(revrev);
};

static char HEXCHAR[] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};

void msyTime::writeHEX(timestamp ts, Stream* stream) {
    //add timestamp
    byte* ts_bytes = (byte*)((void*)&(ts)); 
    for(int i=0;i<8;i++) {
        stream->write(HEXCHAR[(ts_bytes[i] & 0b11110000)>>4]);
        stream->write(HEXCHAR[(ts_bytes[i] & 0b00001111)]);
    }
}

///////////////////////////////////////////////////////////////////////
uint16_t msyTime::getYear(timestamp &ts) {
    time_t t = ts / 1000000; //seconds since 1970
    return year(t);
}

uint16_t msyTime::getMonth(timestamp &ts) {
    time_t t = ts / 1000000; //seconds since 1970
    return month(t);
}

uint16_t msyTime::getDay(timestamp &ts) {
    time_t t = ts / 1000000; //seconds since 1970
    return day(t);
}

uint16_t msyTime::getHour(timestamp &ts) {
    timestamp temp = ts / 1000000;
    time_t t = (uint32_t) temp; //seconds since 1970
    return hour(t);
}

uint16_t msyTime::getMinute(timestamp &ts) {
    timestamp temp = ts / 1000000;
    time_t t = (uint32_t) temp; //seconds since 1970
    return minute(t);
}

uint16_t msyTime::getSecond(timestamp &ts) {
    timestamp temp = ts / 1000000;
    time_t t = (uint32_t) temp; //seconds since 1970
    return second(t);
}

uint16_t msyTime::getMillis(timestamp &ts) {
    uint32_t ms = (ts / 1000) % 1000;
    return (uint16_t) ms;
}

uint16_t msyTime::getMicros(timestamp &ts) {
    uint32_t us = ts % 1000;
    return (uint16_t) us;
}
