#ifndef I2C_H
#define I2C_H
#include <stdint.h>
#include <avr/io.h>

class I2C
{
public:

    enum class MasterMode : bool
    {
        TRANSMITTER = false,
        RECEIVER = true
    };

    enum class TransmissionStatus : uint8_t 
    {
        SUCCESS = 0xFF,
        ERROR = 0xFE
    };

    bool init(uint8_t freqDivisor);
    TransmissionStatus start(MasterMode mode);
    TransmissionStatus sendAddress(uint8_t address);
    TransmissionStatus sendByte(uint8_t byte);
    TransmissionStatus readByte(uint8_t &byte, bool sendAck);
    void stop(void);
private:

    bool waitForTWINT(uint16_t timeout = 20000);
    
};

#endif // I2C_H