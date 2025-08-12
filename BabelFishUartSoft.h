#pragma once

#include "BabelFish.h"
#include <Arduino.h>
#include <SerialPIO.h> // Ensure SoftwareSerial is included

// Forward declare a helper to convert MsgType <-> C-string
static inline const char* msgTypeToString(MsgType type);
static inline MsgType stringToMsgType(const char* str);

class BabelUART_SOFT : public BabelFish {
public:
    BabelUART_SOFT(mutex_t* mutexPtr, SerialPIO &serial, unsigned long baud_rate = 115200);

    // Destructor
    ~BabelUART_SOFT();

    // Initialise the UART communication layer
    bool initialise();

    // Send a BabelMessage over UART
    bool sendMessage(const BabelMessage& msg);

    // Poll for incoming UART messages and pass them to BabelFish
    void pollReceiveAndSend();

private:
    SerialPIO& serial_;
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

    // Disable copy constructor and assignment operator
    BabelUART_SOFT(const BabelUART_SOFT&) = delete;
    BabelUART_SOFT& operator=(const BabelUART_SOFT&) = delete;
    
};