#include "BabelFish.h"
#include "pico/multicore.h"
#include "hardware/sync.h"

// Constructor
BabelFish::BabelFish(mutex_t* mutexPtr)
    : handler_count_(0), mutex_(mutexPtr) {
    // Initialise handler_map_ to nullptr
    for (size_t i = 0; i < MAX_HANDLERS; ++i) {
        handler_map_[i].handler = nullptr;
    }
}

// Destructor
BabelFish::~BabelFish() {
    // Clean up if necessary
}

bool BabelFish::initialise() {
    // Any necessary initialisation for BabelFish
    // For example, initialising queues (already handled by constructors)

    return true;
}

//Queue messages to be sent
bool BabelFish::queueSendMessage(const BabelMessage& msg) {
    // Enqueue the message for sending
    // Blocking (mutex is defined in babel)
    mutex_enter_blocking(BabelFish::mutex_);
    
    if (!send_queue_.push(msg)) {
        handleInternalError(ErrorType::MSG_SEND_FAIL);
        // Release mutex
        mutex_exit(BabelFish::mutex_);
        return false;
    }

    // Release mutex
    mutex_exit(BabelFish::mutex_);
    return true;
}

void BabelFish::processMessages() {
    bool mtx = mutex_try_enter_block_until(BabelFish::mutex_, 50);
    if (!mtx) {
        return;
    }

    // Process received messages by invoking handlers
    while (!recv_queue_.isEmpty()) {
        BabelMessage msg;
        if (recv_queue_.pop(msg)) {
                      
            // Validate msg_type
            if (!isValidMsgType(msg.type)) {
                Serial.println("[BabelFish] Received invalid msg type!");
                handleInternalError(ErrorType::GENERIC_HIT);
                continue;
            }

            // Find and invoke the corresponding handler
            bool handler_found = false;
            for (size_t i = 0; i < handler_count_; ++i) {
                if (handler_map_[i].msg_type == msg.type && handler_map_[i].handler != nullptr) {
                    handler_map_[i].handler(msg);
                    handler_found = true;
                    break;
                }
            }
            if (!handler_found) {
                // No handler registered for this message type
                Serial.print("[BabelFish] No handler registered for received msg type: ");
                Serial.println(static_cast<uint8_t>(msg.type), HEX);
                handleInternalError(ErrorType::GENERIC_HIT);
            }
        }
    }
    // Release mutex
    mutex_exit(BabelFish::mutex_);
}

bool BabelFish::registerHandler(MsgType type, MessageHandler handler) {
    if (handler_count_ >= MAX_HANDLERS) {
        return false; // No space for more handlers
    }
    handler_map_[handler_count_].msg_type = type;
    handler_map_[handler_count_].handler = handler;
    ++handler_count_;
    return true;
}

bool BabelFish::queueRecvMessage(const BabelMessage& msg) {

    //Lock mutex
    mutex_enter_blocking(BabelFish::mutex_);

    if (!recv_queue_.push(msg)) {
        handleInternalError(ErrorType::MSG_READ_FAIL);
        mutex_exit(BabelFish::mutex_);
        return false;
    }

    //Unlock mutex
    mutex_exit(BabelFish::mutex_);

    return true;
}

void BabelFish::handleInternalError(ErrorType error) {
    // Implement error handling, e.g., logging, LED indicators, etc.
    // Example:
    switch(error) {
        case ErrorType::MSG_SEND_FAIL:
            Serial.println("[BabelFish] Error: Message Send Fail");
            break;
        case ErrorType::FATAL:
            Serial.println("[BabelFish] Fatal Error: System Reset");
            // Implement system reset if necessary
            // NVIC_SystemReset(); // For ARM Cortex-M processors
            break;
        case ErrorType::GENERIC_HIT:
            Serial.println("[BabelFish] Warning: Unhandled Message Type");
            break;
        case ErrorType::MODULE_ERR:
            Serial.println("[BabelFish] Module Error");
            break;
        case ErrorType::MSG_READ_FAIL:
            Serial.println("[BabelFish] Error: Message Read Fail");
            break;
        default:
            Serial.println("[BabelFish] Unknown Error");
            break;
    }
}

bool BabelFish::hasHandler(MsgType type) const {
    for (size_t i = 0; i < handler_count_; ++i) {
        if (handler_map_[i].msg_type == type) {
            return true;
        }
    }
    return false;
}

bool BabelFish::isValidMsgType(MsgType type) const {
    // Define a list of all valid MsgType values
    switch (type) {
        case MsgType::RQT:
        case MsgType::SET:
        case MsgType::RST:
        case MsgType::UNC:
        case MsgType::SOF:
        case MsgType::DBG:
        case MsgType::DMP:
        case MsgType::SFT:
        case MsgType::MOV:
        case MsgType::MOW:
        case MsgType::GET:
        case MsgType::MOA:
        case MsgType::TLM:
        case MsgType::TLT:
        case MsgType::WHO:
        case MsgType::FCK:
        case MsgType::CNK:
        case MsgType::NUL:
            return true;
        default:
            return false;
    }
}

/*
	Float conversion stuff taken from here:
	https://stackoverflow.com/questions/1659440/32-bit-to-16-bit-floating-point-conversion/60047308#60047308
*/
unsigned int BabelFish::as_uint(const float x) 
{
    return *(unsigned int*)&x;
}

float BabelFish::as_float(const unsigned int x) 
{
    return *(float*)&x;
}

float BabelFish::f16_to_f32(unsigned short ip) 
{
	const unsigned int e = (ip&0x7C00)>>10; // exponent
    const unsigned int m = (ip&0x03FF)<<13; // mantissa
    const unsigned int v = as_uint((float)m)>>23; // evil log2 bit hack to count leading zeros in denormalized format
    return as_float((ip&0x8000)<<16 | (e!=0)*((e+112)<<23|m) | ((e==0)&(m!=0))*((v-37)<<23|((m<<(150-v))&0x007FE000))); // sign : normalized : denormalized
	
}

unsigned short BabelFish::f32_to_f16(float ip)
{
	const unsigned int b = as_uint(ip)+0x00001000; // round-to-nearest-even: add last bit after truncated mantissa
    const unsigned int e = (b&0x7F800000)>>23; // exponent
    const unsigned int m = b&0x007FFFFF; // mantissa; in line below: 0x007FF000 = 0x00800000-0x00001000 = decimal indicator flag - initial rounding
    return (b&0x80000000)>>16 | (e>112)*((((e-112)<<10)&0x7C00)|m>>13) | ((e<113)&(e>101))*((((0x007FF000+m)>>(125-e))+1)>>1) | (e>143)*0x7FFF; // sign : normalized : denormalized : saturate
}

int BabelFish::send_q_size() 
{
    return (int) send_queue_.size();
}

int BabelFish::recv_q_left()
{
    return (int) recv_queue_.size();
}