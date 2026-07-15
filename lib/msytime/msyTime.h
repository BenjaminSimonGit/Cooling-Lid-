#ifndef MSYTIME_H
#define MSYTIME_H

#include <stdint.h>
#include <Stream.h>

typedef uint64_t timestamp;

class msyTime {
private:
    static volatile uint32_t overrun_counter; //Keeps track of how many times micros has been overrun.
    static volatile uint32_t lastMicros;
    static volatile uint64_t micros_offset;
public:
    static timestamp getTimeStamp();

    static int32_t setTime(timestamp newTime);

    static void update();

    static uint16_t getYear(timestamp &t);
    static uint16_t getMonth(timestamp &t);
    static uint16_t getDay(timestamp &t);
    static uint16_t getHour(timestamp &t);
    static uint16_t getMinute(timestamp &t);
    static uint16_t getSecond(timestamp &t);
    static uint16_t getMillis(timestamp &t);
    static uint16_t getMicros(timestamp &t);

    static void writeDEC(timestamp ts, Stream* stream);
    static void writeHEX(timestamp ts, Stream* stream);
};

template<class T>
struct TimestampedValue {
    T value;
    timestamp ts;
    bool changed = true;
    
    TimestampedValue() {};
    TimestampedValue(T _val) {value = _val; ts=msyTime::getTimeStamp(); changed = true;};              //assign
    TimestampedValue(T _val, timestamp _t) {value = _val; ts = _t; changed = true;};                   //assign
    TimestampedValue(const TimestampedValue<T> &tv) {value = tv.value; ts = tv.ts; changed = tv.changed;};   //copy
    
    T getValue() {return value;};
    void setValue(T _val) {value = _val;};
    
    timestamp getTimestamp() {return ts;};
    void setTimestamp(timestamp _ts) {ts =_ts;};

    bool set(T _value) {return set(_value,msyTime::getTimeStamp());};
    bool set(T _value, timestamp _ts ) {
        bool _changed = false;
        if(value != _value || ts != _ts) _changed = true;
        setValue(_value);
        setTimestamp(_ts);
        if(_changed) changed = true;
        return _changed; //Return true only if the value was updated, even if this.changed is true
    }

    bool set(TimestampedValue<T> other) {
        return set(other.value, other.ts);
    };

    template<class T2>
    operator T2() const {return (T2) value;} // This is the conversion operator

    TimestampedValue<T>& operator+=(const float& rhs) {
        this->value += rhs;
        return *this; // return the result by reference
    }
    
    bool operator!=(const float& rhs) {
        return rhs != this->value;
    }

    bool operator==(const float& rhs) {
        return rhs == this->value;
    }
};

#endif
