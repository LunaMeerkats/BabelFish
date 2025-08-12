#ifndef BABEL_FISH_H
#define BABEL_FISH_H

#include "msg_queue.h" // Revised message queue header
#include <stdint.h>
#include <string.h>    // For memcpy
#include <Arduino.h>   // For Serial.print and related functions
#include "pico/multicore.h"
#include "hardware/sync.h"

// Define the maximum data size for messages
constexpr size_t MAX_DATA_SIZE = 8;

// Enumeration for message types using enum class for type safety
enum class MsgType : uint16_t { // Use uint16_t to support up to 0x7FF
    // Request Commands
    RQT = 0x000, // Status request
    SET = 0x001, // Change parameter
    RST = 0x002, // Reset to default parameters
    UNC = 0x003, // Request a specific heartbeat
    SOF = 0x004, // Sound off, modules send heartbeat
    DBG = 0x005, // Debug mode enable
    DMP = 0x006, // Dump telemetry data
    SFT = 0x007, // Self test
    MOV = 0x008, // Generic move command
    MOW = 0x009, // Move wheel
    GET = 0x00A, // Request a chunk
    MOA = 0x00B, // Move arm

    // Response Identification
    TLM = 0x010, // Telemetry data
    TLT = 0x011, // Telemetry with targets
    WHO = 0x012, // Response to UNC and SOF
    FCK = 0x013, // Error code
    CNK = 0x014, // Chunk part of stream

    NUL = 0x015  // No message
};

// Enumeration for error types
enum class ErrorType : uint8_t {
    MSG_OK,               // Handled by module code
    GENERIC_HIT,          // Not handled by module
    FATAL,                // The Babel driver failed
    MODULE_ERR,           // The module handled the msg but failed
    MSG_SEND_FAIL,        // Improperly formatted message on sending
    MSG_READ_FAIL,        // Improperly formatted message on reading
    UNKNOWN_ERROR         // Undefined error
};

// Enumeration for data types (unused in CAN transmission)
enum class DataType : uint8_t
{
    INT8 = 0x00,
    UINT8 = 0x01,
    INT16 = 0x02,
    UINT16 = 0x03,
    INT32 = 0x04,
    INT64 = 0x05,
    FLOAT16 = 0x06,
    FLOAT32 = 0x07,
    FLOAT64 = 0x08,
    BOOL = 0x09,
    ASCII = 0x0A
};

// Structure of a Babel message (8-byte data payload)
struct BabelMessage {
    MsgType type;
    uint8_t data[MAX_DATA_SIZE]; // 8 bytes of data

    BabelMessage() : type(MsgType::NUL) { // Initialize with a default MsgType
        memset(data, 0, MAX_DATA_SIZE);
    }
};

// Forward declaration of BabelFish class
class BabelFish;

// Message handler signature
using MessageHandler = void (*)(const BabelMessage&);

// Structure for mapping messages to their handlers
struct MessageMapElement {
    MsgType msg_type;
    MessageHandler handler;
};

class BabelFish {
public:
    // Constructor
    BabelFish(mutex_t* mutexPtr);

    // Destructor
    ~BabelFish();

    // Initialise the BabelFish system
    bool initialise();

    // Send a message by enqueuing it to the send queue
    bool queueSendMessage(const BabelMessage& msg);

    // Actually send a message over the physical layer
    virtual bool sendMessage(const BabelMessage& msg){
        handleInternalError(ErrorType::MODULE_ERR);
        return false;
    }

    // Process received messages by invoking handlers
    void processMessages();

    // Register a message handler
    bool registerHandler(MsgType type, MessageHandler handler);

    // Callback invoked by communication layers when data is received
    bool onDataReceived(const BabelMessage& msg); // Modified to take const reference

    // Accessors for queues (optional)
    MsgQueue<BabelMessage, 100>& getSendQueue() { return send_queue_; }
    MsgQueue<BabelMessage, 100>& getReceiveQueue() { return recv_queue_; }

    // Expose error handling (optional)
    void handleInternalError(ErrorType error);

    // Function to check if a handler exists for a given MsgType
    bool hasHandler(MsgType type) const;

    // Function to validate MsgType
    bool isValidMsgType(MsgType type) const;

    // Function to get the current number of handlers
    size_t getHandlerCount() const { return handler_count_; }

    // Floating point conversion functions
    float f16_to_f32(unsigned short ip);
    unsigned short f32_to_f16(float ip);

    // Queue status functions
    int send_q_size();
    int recv_q_left();

protected:
    // Mutex for thread safety
    mutex_t* mutex_;

    // Decode command string to MsgType
    MsgType decodeCommandString(const char* cmd) const;

    // Maximum number of message handlers
    static constexpr size_t MAX_HANDLERS = 20;

    // Array of message handlers
    MessageMapElement handler_map_[MAX_HANDLERS];
    size_t handler_count_;

    // Receive and send queues
    MsgQueue<BabelMessage, 100> recv_queue_; // Queue size 100
    MsgQueue<BabelMessage, 100> send_queue_; // Queue size 100

    // Internal queue handling
    bool queueRecvMessage(const BabelMessage& msg);

    // Utility functions for float conversion
    unsigned int as_uint(const float x);
    float as_float(const unsigned int x);
};

#endif // BABEL_FISH_H
