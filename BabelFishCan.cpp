#include "BabelFishCan.h"
#include <Arduino.h>
#include <string.h>   // For memcpy

// Constructor
BabelCAN::BabelCAN(mutex_t* mutexPtr, SPIClass *spi_bus, uint8_t cs_pin) : 
    BabelFish(mutexPtr), can_(spi_bus, cs_pin), cs_pin_(cs_pin) {}

// Destructor
BabelCAN::~BabelCAN() {
    // Perform any necessary cleanup
}

// Initialise the CAN communication layer
bool BabelCAN::initialise() {
    // Initialise CAN bus at 500 kbps
    byte status = can_.begin(MCP_ANY, CAN_500KBPS, MCP_16MHZ);
    if (status == CAN_OK) {
        Serial.println("[BabelCAN] MCP2515 CAN initialised successfully!");
    } else {
        Serial.print("[BabelCAN] MCP2515 CAN initialisation failed with status: ");
        Serial.println(status);
        return false;
    }

    // Set CAN to normal mode
    can_.setMode(MCP_NORMAL);
    return true;
}

// Send a BabelMessage over CAN
bool BabelCAN::sendMessage(const BabelMessage& msg) {
    return canSend(msg);
}

// Poll for incoming CAN messages and pass them to BabelFish
void BabelCAN::pollReceiveAndSend() {
    // Check if a CAN message is available
    if (can_.checkReceive() == CAN_MSGAVAIL) {
        unsigned long rxId;
        byte len = 0;
        byte rxBuf[MAX_DATA_SIZE];
        if (can_.readMsgBuf(&rxId, &len, rxBuf) == 0) {
            // Extract MsgType from CAN ID
            MsgType receivedType = static_cast<MsgType>(rxId & 0x7FF);

            if (!isValidMsgType(receivedType)) {
                Serial.println("[BabelCAN] Received invalid msg type!");
                return;
            }

            if (len > MAX_DATA_SIZE) {
                Serial.println("[BabelCAN] Received CAN message exceeds MAX_DATA_SIZE.");
                handleInternalError(ErrorType::MSG_READ_FAIL);
                return;
            }

            // Prepare BabelMessage
            BabelMessage msg;
            memcpy(msg.data, rxBuf, len);
            msg.type = receivedType;

            // Enqueue the message for processing
            queueRecvMessage(msg);

            // Process the messages in the recv queue
            processMessages();

        } else {
            Serial.println("[BabelCAN] Error reading CAN message. - No message found, bypassed checkRecieve() check somehow");
        }
    }

    // Handle sending messages from BabelFish's send queue
    while (!getSendQueue().isEmpty()) {
        BabelMessage msg;
        if (getSendQueue().pop(msg)) {
            if (!canSend(msg)) {
                handleInternalError(ErrorType::MSG_SEND_FAIL);
            }
        }
    }
}

// Internal method to handle sending messages
bool BabelCAN::canSend(const BabelMessage& msg) {
    // Validate msg_type using BabelFish's validation functions
    if (!isValidMsgType(msg.type)) {
        Serial.println("[BabelCAN] Attempt to send invalid msg type!");
        return false;
    }

    /*
    // Optionally, check if a handler exists
    if (!hasHandler(msg.type)) {
        Serial.println("[BabelCAN] No handler registered for this msg type!");
    }
    */

    // Define the CAN ID based on msg_type
    unsigned long txId = static_cast<uint16_t>(msg.type) & 0x7FF; // 11-bit CAN ID

    // Create a temporary mutable buffer
    byte buffer[MAX_DATA_SIZE];
    memcpy(buffer, msg.data, MAX_DATA_SIZE);

    // Send the CAN message with 8-byte data payload
    byte sndStat = can_.sendMsgBuf(txId, 0, MAX_DATA_SIZE, buffer);
    if (sndStat == CAN_OK) {
        Serial.println("[BabelCAN] Message sent successfully!");
        return true;
    } else {
        Serial.print("[BabelCAN] Error Sending Message. Status: ");
        Serial.println(sndStat);
        return false;
    }
}
