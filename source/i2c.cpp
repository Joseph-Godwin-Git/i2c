#include "i2c.h"

static I2C::MasterMode masterMode;
/*
* Initialize I2C as bus master
*
* I2C frequency should be set at least 16 times less than the slave CPU
* frequency.
*
*     F_I2C = F_CPU / (16 + (2 * TWBR * TWSR_prescalar))
*/
bool I2C::init(uint8_t freqDivisor)
{
    // Greater than 16 => Driven by Hardware Requirement
    // Less than 526   => MAXs TWBR Value for Prescalar of 1
    // freqDivisor should be an even number
    if (freqDivisor < 16 || freqDivisor > 526 || freqDivisor % 2 == 1)
    {
        return false;
    }

    TWSR &= ~((1 << TWPS1) | (1 << TWPS0)); // Set prescaler = 1
    TWBR = (freqDivisor - 16) / 2;

    return true;
}

/*
 * Transmit start condition
 *
 * I2C commands are initiated by the master with a START condition. A START
 * condition is performed by the master actively pulling SDA low while SCL
 * remains high. After the START condition the bus is busy and can only be used
 * by another master only after a STOP condition is detected.
 *
 * Arguments:
 *      mode    The request control state of the master (transmit or receive).
 *              State of mode will control the R/W bit value.
 *
 * Returns:
 *     Transmission status code.
 */
I2C::TransmissionStatus I2C::start(MasterMode mode)
{
    I2C::TransmissionStatus status = I2C::TransmissionStatus::ERROR;
    masterMode = mode;

    /* Clear interrupt flag, issue start command */
    TWCR |= (1<<TWINT) | (1<<TWSTA) | (1<<TWEN);

    /* Wait until start is transmitted */
    if(!I2C::waitForTWINT())
    {
        return status;
    }

    switch(TWSR & 0xF8)
    {
        case 0x08:
        case 0x10:
        {
            status = I2C::TransmissionStatus::SUCCESS;
            break;
        }
        default:
        {
            status = I2C::TransmissionStatus::ERROR;
        }
    }

    return status;
}

I2C::TransmissionStatus I2C::sendAddress(uint8_t address)
{

    address = address<<1;
    
    I2C::TransmissionStatus status = I2C::TransmissionStatus::ERROR;

    TWDR = address + static_cast<uint8_t>(masterMode);
    TWCR = (1 << TWINT | 1 << TWEN);

    /* Wait until start is transmitted */
    if(!I2C::waitForTWINT())
    {
        return status;
    }

    switch (TWSR & 0xF8)
    {
        // 0x18 = SLA+W sent, ACK received
        // 0x40 = SLA+R sent, ACK received
        case 0x18:
            status = (masterMode == I2C::MasterMode::TRANSMITTER) ? I2C::TransmissionStatus::SUCCESS : I2C::TransmissionStatus::ERROR;
            break;
        case 0x40:
            status = (masterMode == I2C::MasterMode::RECEIVER) ? I2C::TransmissionStatus::SUCCESS : I2C::TransmissionStatus::ERROR;
            break;
        default:
            status = I2C::TransmissionStatus::ERROR;
            break;
    }

    return status;
}

I2C::TransmissionStatus I2C::sendByte(uint8_t byte)
{
    I2C::TransmissionStatus status = I2C::TransmissionStatus::ERROR;

    TWDR = byte;
    TWCR = (1 << TWINT | 1 << TWEN); // Clear interrupt flag

    /* Wait until start is transmitted */
    if(!I2C::waitForTWINT())
    {
        return status;
    }

    switch(TWSR & 0xF8)
    {
        case 0x28:
            status = I2C::TransmissionStatus::SUCCESS;
            break;
        default:
            status = I2C::TransmissionStatus::ERROR;
            break;
    }

    return status;
}

I2C::TransmissionStatus I2C::readByte(uint8_t &byte, bool sendAck)
{
    I2C::TransmissionStatus status = I2C::TransmissionStatus::ERROR;

    // Set TWEA if ACK should be sent, else send NACK
    TWCR = (1 << TWINT) | (1 << TWEN) | (sendAck ? (1 << TWEA) : 0);

    /* Wait until start is transmitted */
    if(!I2C::waitForTWINT())
    {
        return status;
    }
    
    // Check status
    uint8_t twiStatus = TWSR & 0xF8;
    if ((sendAck && twiStatus == 0x50) || (!sendAck && twiStatus == 0x58))
    {
        byte = TWDR;
        status = I2C::TransmissionStatus::SUCCESS;
    }

    return status;
}

bool I2C::waitForTWINT(uint16_t timeout)
{
    while(!(TWCR & (1 << TWINT)))
    {
        if(--timeout == 0)
            return false;
    }
    return true;
}

void I2C::stop(void)
{
    TWCR |= (1<<TWINT) | (1<<TWSTO);
    while ((TWCR & (1 << TWSTO))); // wait until stop transmitted
}