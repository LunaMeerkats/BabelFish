#include "BabelFishUart.h"
#include <Arduino.h>
#include <string.h> // For memcpy, memset, strcmp, strtok

// --------------------------
//  Helper Functions
// --------------------------

// Convert from MsgType to string
static inline const char* msgTypeToString(MsgType type) {
    switch (type) {
        case MsgType::RQT: return "RQT";
        case MsgType::SET: return "SET";
        case MsgType::RST: return "RST";
        case MsgType::UNC: return "UNC";
        case MsgType::SOF: return "SOF";
        case MsgType::DBG: return "DBG";
        case MsgType::DMP: return "DMP";
        case MsgType::SFT: return "SFT";
        case MsgType::MOV: return "MOV";
        case MsgType::MOW: return "MOW";
        case MsgType::GET: return "GET";
        case MsgType::MOA: return "MOA";
        case MsgType::TLM: return "TLM";
        case MsgType::TLT: return "TLT";
        case MsgType::WHO: return "WHO";
        case MsgType::FCK: return "FCK";
        case MsgType::CNK: return "CNK";
        case MsgType::NUL: return "NUL";
        default:           return "UNK"; // Unknown
    }
}

// Convert from string to MsgType
static inline MsgType stringToMsgType(const char* str) {
    if (strcmp(str, "RQT") == 0) return MsgType::RQT;
    if (strcmp(str, "SET") == 0) return MsgType::SET;
    if (strcmp(str, "RST") == 0) return MsgType::RST;
    if (strcmp(str, "UNC") == 0) return MsgType::UNC;
    if (strcmp(str, "SOF") == 0) return MsgType::SOF;
    if (strcmp(str, "DBG") == 0) return MsgType::DBG;
    if (strcmp(str, "DMP") == 0) return MsgType::DMP;
    if (strcmp(str, "SFT") == 0) return MsgType::SFT;
    if (strcmp(str, "MOV") == 0) return MsgType::MOV;
    if (strcmp(str, "MOW") == 0) return MsgType::MOW;
    if (strcmp(str, "GET") == 0) return MsgType::GET;
    if (strcmp(str, "MOA") == 0) return MsgType::MOA;
    if (strcmp(str, "TLM") == 0) return MsgType::TLM;
    if (strcmp(str, "TLT") == 0) return MsgType::TLT;
    if (strcmp(str, "WHO") == 0) return MsgType::WHO;
    if (strcmp(str, "FCK") == 0) return MsgType::FCK;
    if (strcmp(str, "CNK") == 0) return MsgType::CNK;
    if (strcmp(str, "NUL") == 0) return MsgType::NUL;

    // Otherwise unknown; treat as NUL or handle separately
    return MsgType::NUL;
}

// --------------------------
//   BabelUART methods
// --------------------------

BabelUART::BabelUART(mutex_t* mutexPtr, int rx_pin, int tx_pin, SerialUART &serial, unsigned long baud_rate)
    : BabelFish(mutexPtr),
      baud_rate_(baud_rate),
      buffer_index_(0),
      rx_pin_(rx_pin),
      tx_pin_(tx_pin),
      serial_(serial)
{
    // Additional initialisation if necessary
    //_serial = serial;
}

BabelUART::~BabelUART() {
    // Perform any necessary cleanup
}

bool BabelUART::initialise() {
    // Set the UART TX and RX pins (if your platform requires this; adjust as needed)
    // gpio_set_function(tx_pin_, GPIO_FUNC_UART); // TX
    // gpio_set_function(rx_pin_, GPIO_FUNC_UART); // RX
    serial_.setPinout(tx_pin_, rx_pin_);
    serial_.setFIFOSize(256);

    // Begin UART communication
    serial_.begin(baud_rate_);

    Serial.println("[BabelUART] UART initialised successfully at baud rate: " + String(baud_rate_));
    return true;
}

bool BabelUART::sendMessage(const BabelMessage& msg) {
    return uartSend(msg);
}

void BabelUART::pollReceiveAndSend() {
    // 1) Read incoming data until newline
   if (serial_.available()) {
        String ip = serial_.readStringUntil('\n');
        buffer_index_ = ip.length() - 1; //May need to add or subtract to make correct size
        if (buffer_index_ >= UART_BUFFER_SIZE - 1) {
            Serial.println("[BabelUART] UART buffer overflow.");
            buffer_index_ = 0; // Reset on overflow
        } else {
            ip.toCharArray(uart_buffer_, UART_BUFFER_SIZE);
        }

        // Serial.printf("buffer index = %d\n", buffer_index_);
        // for (int i = 0; i <= buffer_index_; i++) {
        //     Serial.printf("%d: %c\n", i, uart_buffer_[i]);
        // }

        if (buffer_index_ != 0) {
            bool parseSuccess = parseLine(uart_buffer_, buffer_index_);
            if (!parseSuccess) {
                Serial.println("[BabelUART] Failed to parse line.");
            }
            //Reset buffer for next line
            buffer_index_ = 0;
        }
    }
    
    //Serial.println("[BabelUART] Getting messages from BabelFish...");
    // 2) Handle sending messages from BabelFish's send queue
    while (!getSendQueue().isEmpty()) {
        BabelMessage msg;
        if (getSendQueue().pop(msg)) {
            if (!uartSend(msg)) {
                handleInternalError(ErrorType::MSG_SEND_FAIL);
            }
        }
    }
}

// ----------------------------------------------
//  Sending a message in ASCII-based format
// ----------------------------------------------
bool BabelUART::uartSend(const BabelMessage& msg) {
    // Ensure msg type is valid
    if (!isValidMsgType(msg.type)) {
        Serial.println("[BabelUART] Attempt to send invalid msg type!");
        return false;
    }

    // // Optionally check if a handler exists
    // if (!hasHandler(msg.type)) {
    //     Serial.printf("[BabelUART] No handler registered for this msg type: %d!\n", msg.type);
    // }

    // Convert message type to its string label
    const char* typeStr = msgTypeToString(msg.type);

    // Build the send buffer in ASCII
    //
    // Format:
    //   TYPE:byte0:byte1:...:byteN\n
    // For simplicity, we interpret the entire msg.data as bytes in decimal form.
    // Adjust if you want to parse them as hex, or convert them to integers, etc.
    //
    // We'll just loop until we hit MAX_DATA_SIZE or 0-terminator. 
    // Or you can store a "data length" in BabelMessage if you prefer.
    char sendBuffer[256] = {0};
    size_t offset = 0;

    // Add "TYPE:"
    offset += snprintf(sendBuffer + offset, sizeof(sendBuffer) - offset, "%s", typeStr);

    // We only add the colon + data if there's at least one data byte that isn't 0
    // (or you might always do it if you want to see trailing zeros).
    // bool hasNonZeroData = false;
    // for (size_t i = 0; i < MAX_DATA_SIZE; i++) {
    //     if (msg.data[i] != 0) {
    //         hasNonZeroData = true;
    //         break;
    //     }
    // }

    for (size_t i = 0; i < MAX_DATA_SIZE; i++) {
        // Stop if further bytes are zero and you want to skip them
        // or if you'd prefer to always send all data, remove this condition.
        offset += snprintf(sendBuffer + offset, sizeof(sendBuffer) - offset, ":0x%.2x", msg.data[i]);
    }

    // Append newline
    offset += snprintf(sendBuffer + offset, sizeof(sendBuffer) - offset, "\n");

    // Send
    serial_.print(sendBuffer);
    serial_.flush();

    Serial.print("[BabelUART] Message sent: ");
    Serial.print(sendBuffer); // includes newline
    return true;
}

// -------------------------------------------------
//  Parsing a line into a BabelMessage
// -------------------------------------------------
bool BabelUART::parseLine(const char* line, size_t length) {
    // Quick checks
    if (!line || length == 0) {
        return false;
    }

    // Copy line into a temp buffer because strtok modifies the string
    char tempBuf[256];
    strncpy(tempBuf, line, sizeof(tempBuf) - 1);
    tempBuf[sizeof(tempBuf) - 1] = '\0';

    char* token = strtok(tempBuf, ":");
    if (!token) {
        Serial.println("[BabelUART] parseLine() -- no tokens found.");
        return false;
    }

    // Convert token to MsgType
    MsgType parsedType = stringToMsgType(token);
    if (!isValidMsgType(parsedType)) {
        Serial.print("[BabelUART] Unknown or invalid message type: ");
        Serial.println(token);
        return false;
    }

    // Build a BabelMessage
    BabelMessage msg;
    msg.type = parsedType;
    memset(msg.data, 0, MAX_DATA_SIZE); // Clear data array

    // Grab subsequent tokens as hex data bytes
    size_t index = 0;
    while (index < MAX_DATA_SIZE) {
        token = strtok(nullptr, ":");
        if (!token) {
            break; // no more tokens
        }
        // Skip empty tokens
        if (strlen(token) == 0) {
            continue;
        }
        msg.data[index] = static_cast<uint8_t>(strtol(token, nullptr, 16));
        index++;
    }
    handleReceivedUARTMessage(msg);
    return true;
}

void BabelUART::handleReceivedUARTMessage(const BabelMessage& msg) {
    // Enqueue the message for the BabelFish base class to process
    queueRecvMessage(msg);
    // Then process (which typically calls the registered callback/handler)
    processMessages();
}