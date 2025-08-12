#ifndef BABEL_UART_H
#define BABEL_UART_H

#include "BabelFish.h"
#include <Arduino.h>        // For HardwareSerial
#include <HardwareSerial.h> // Ensure HardwareSerial is included

// Forward declare a helper to convert MsgType <-> C-string
static inline const char* msgTypeToString(MsgType type);
static inline MsgType stringToMsgType(const char* str);

class BabelUART : public BabelFish {
public:
    BabelUART(mutex_t* mutexPtr, int rx_pin, int tx_pin, SerialUART &serial, unsigned long baud_rate = 115200);

    // Destructor
    ~BabelUART();

    // Initialise the UART communication layer
    bool initialise();

    // Send a BabelMessage over UART
    bool sendMessage(const BabelMessage& msg);

    // Poll for incoming UART messages and pass them to BabelFish
    void pollReceiveAndSend();

private:
    SerialUART& serial_;
    unsigned long baud_rate_;

    // Internal buffer to store incoming ASCII data
    static const size_t UART_BUFFER_SIZE = 256;
    char uart_buffer_[UART_BUFFER_SIZE];
    size_t buffer_index_;

    // Internal method to handle sending messages
    bool uartSend(const BabelMessage& msg);

    // Internal method to handle received UART messages
    void handleReceivedUARTMessage(const BabelMessage& msg);

    // Parse a line of text (ending in '\n') into a BabelMessage
    bool parseLine(const char* line, size_t length);

    // Define the pins for UART
    int tx_pin_;
    int rx_pin_;

    // Disable copy constructor and assignment operator
    BabelUART(const BabelUART&) = delete;
    BabelUART& operator=(const BabelUART&) = delete;
    
};

#endif // BABEL_UART_H