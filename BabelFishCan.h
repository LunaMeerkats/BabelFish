#ifndef BABEL_CAN_H
#define BABEL_CAN_H

#include "BabelFish.h"
#include <mcp_can.h> // MCP_CAN library
#include <SPI.h>

class BabelCAN : public BabelFish {
public:
    // Constructor accepting the CS pin for the MCP_CAN module
    BabelCAN(mutex_t* mutexPtr, SPIClass *spi_bus, uint8_t cs_pin);

    // Destructor
    ~BabelCAN();

    // Initialise the CAN communication layer
    bool initialise();

    // Send a BabelMessage over CAN
    bool sendMessage(const BabelMessage& msg);

    // Poll for incoming CAN messages and pass them to BabelFish
    void pollReceiveAndSend();

private:
    MCP_CAN can_;                // MCP_CAN object for CAN communication
    uint8_t cs_pin_;             // Chip Select pin for MCP_CAN
    SPIClass* spi_;

    // Internal method to handle sending messages
    bool canSend(const BabelMessage& msg);

    // Internal method to handle received CAN messages
    void handleReceivedCANMessage(unsigned long id, byte len, byte* data);
};

#endif // BABEL_CAN_H
