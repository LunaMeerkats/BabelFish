#include "BabelParam.h"
#include <Arduino.h>

// ------------------------------
// Initialize the context with your array
// ------------------------------
BabelParam::BabelParam(BabelTarget* pArray, uint8_t arraySize)
: context({nullptr, 0})
{
    // Check for nullptr
    if (pArray == nullptr)
    {
        BabelParam::handleError("Null pointer passed to BabelParam");
        return;
    }
    if (arraySize == 0)
    {
        BabelParam::handleError("Array size is 0 in BabelParam");
        return;
    }
    // Initialize the context
    context.pTargets   = pArray;
    context.numTargets = arraySize;
}

float BabelParam::f16_to_f32(unsigned short ip) 
{
	const unsigned int e = (ip&0x7C00)>>10; // exponent
    const unsigned int m = (ip&0x03FF)<<13; // mantissa
    const unsigned int v = as_uint((float)m)>>23; // evil log2 bit hack to count leading zeros in denormalized format
    return as_float((ip&0x8000)<<16 | (e!=0)*((e+112)<<23|m) | ((e==0)&(m!=0))*((v-37)<<23|((m<<(150-v))&0x007FE000))); // sign : normalized : denormalized
	
}

unsigned short BabelParam::f32_to_f16(float ip)
{
	const unsigned int b = as_uint(ip)+0x00001000; // round-to-nearest-even: add last bit after truncated mantissa
    const unsigned int e = (b&0x7F800000)>>23; // exponent
    const unsigned int m = b&0x007FFFFF; // mantissa; in line below: 0x007FF000 = 0x00800000-0x00001000 = decimal indicator flag - initial rounding
    return (b&0x80000000)>>16 | (e>112)*((((e-112)<<10)&0x7C00)|m>>13) | ((e<113)&(e>101))*((((0x007FF000+m)>>(125-e))+1)>>1) | (e>143)*0x7FFF; // sign : normalized : denormalized : saturate
}

unsigned int BabelParam::as_uint(const float x) 
{
    return *(unsigned int*)&x;
}

float BabelParam::as_float(const unsigned int x) 
{
    return *(float*)&x;
}

// ------------------------------
// Local error handler
// ------------------------------
void BabelParam::handleError(const char* msg)
{
    // Print an error message
    Serial.print("[BabelParam] ERROR: ");
    Serial.println(msg);
}

// ------------------------------
// A helper to check if an address is valid
// ------------------------------
bool BabelParam::validAddress(int address)
{
    return (context.pTargets != nullptr &&
            address >= 0 &&
            address < context.numTargets);
}

// =============================
//          Setters
// =============================

void BabelParam::setTargetInt8(int address, int8_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetInt8");
        return;
    }
    if (context.pTargets[address].type != DataType::INT8)
    {
        BabelParam::handleError("DataType mismatch in setTargetInt8");
        return;
    }
    *context.pTargets[address].targetPointer.int8Ptr = value;
}

void BabelParam::setTargetUInt8(int address, uint8_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetUInt8");
        return;
    }
    if (context.pTargets[address].type != DataType::UINT8)
    {
        BabelParam::handleError("DataType mismatch in setTargetUInt8");
        return;
    }
    *context.pTargets[address].targetPointer.uint8Ptr = value;
}

void BabelParam::setTargetInt32(int address, int32_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetInt32");
        return;
    }
    if (context.pTargets[address].type != DataType::INT32)
    {
        BabelParam::handleError("DataType mismatch in setTargetInt32");
        return;
    }
    *context.pTargets[address].targetPointer.int32Ptr = value;
}

void BabelParam::setTargetInt64(int address, int64_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetInt64");
        return;
    }
    if (context.pTargets[address].type != DataType::INT64)
    {
        BabelParam::handleError("DataType mismatch in setTargetInt64");
        return;
    }
    *context.pTargets[address].targetPointer.int64Ptr = value;
}

void BabelParam::setTargetFloat16(int address, uint16_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetFloat16");
        return;
    }
    if (context.pTargets[address].type != DataType::FLOAT16)
    {
        BabelParam::handleError("DataType mismatch in setTargetFloat16");
        return;
    }
    // Convert to float32 for storage
    *context.pTargets[address].targetPointer.float16Ptr = f16_to_f32(value);
}

void BabelParam::setTargetFloat32(int address, float value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetFloat32");
        return;
    }
    if (context.pTargets[address].type != DataType::FLOAT32)
    {
        BabelParam::handleError("DataType mismatch in setTargetFloat32");
        return;
    }
    *context.pTargets[address].targetPointer.float32Ptr = value;
}

void BabelParam::setTargetFloat64(int address, double value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetFloat64");
        return;
    }
    if (context.pTargets[address].type != DataType::FLOAT64)
    {
        BabelParam::handleError("DataType mismatch in setTargetFloat64");
        return;
    }
    *context.pTargets[address].targetPointer.float64Ptr = value;
}

void BabelParam::setTargetBool(int address, bool value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetBool");
        return;
    }
    if (context.pTargets[address].type != DataType::BOOL)
    {
        BabelParam::handleError("DataType mismatch in setTargetBool");
        return;
    }
    *context.pTargets[address].targetPointer.boolPtr = value;
}

void BabelParam::setTargetChar(int address, char value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setTargetChar");
        return;
    }
    if (context.pTargets[address].type != DataType::ASCII)
    {
        BabelParam::handleError("DataType mismatch in setTargetChar");
        return;
    }
    *context.pTargets[address].targetPointer.asciiPtr = value;
}

void BabelParam::setParamInt8(int address, int8_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamInt8");
        return;
    }
    if (context.pTargets[address].type != DataType::INT8)
    {
        BabelParam::handleError("DataType mismatch in setParamInt8");
        return;
    }
    *context.pTargets[address].paramPointer.int8Ptr = value;
}

void BabelParam::setParamUInt8(int address, uint8_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamUInt8");
        return;
    }
    if (context.pTargets[address].type != DataType::UINT8)
    {
        BabelParam::handleError("DataType mismatch in setParamUInt8");
        return;
    }
    *context.pTargets[address].paramPointer.uint8Ptr = value;
}

void BabelParam::setParamInt32(int address, int32_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamInt32");
        return;
    }
    if (context.pTargets[address].type != DataType::INT32)
    {
        BabelParam::handleError("DataType mismatch in setParamInt32");
        return;
    }
    *context.pTargets[address].paramPointer.int32Ptr = value;
}

void BabelParam::setParamInt64(int address, int64_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamInt64");
        return;
    }
    if (context.pTargets[address].type != DataType::INT64)
    {
        BabelParam::handleError("DataType mismatch in setParamInt64");
        return;
    }
    *context.pTargets[address].paramPointer.int64Ptr = value;
}

void BabelParam::setParamFloat16(int address, uint16_t value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamFloat16");
        return;
    }
    if (context.pTargets[address].type != DataType::FLOAT16)
    {
        BabelParam::handleError("DataType mismatch in setParamFloat16");
        return;
    }
    // Convert to float32 for storage
    *context.pTargets[address].paramPointer.float16Ptr = f16_to_f32(value);
}

void BabelParam::setParamFloat32(int address, float value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamFloat32");
        return;
    }
    if (context.pTargets[address].type != DataType::FLOAT32)
    {
        BabelParam::handleError("DataType mismatch in setParamFloat32");
        return;
    }
    *context.pTargets[address].paramPointer.float32Ptr = value;
}

void BabelParam::setParamFloat64(int address, double value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamFloat64");
        return;
    }
    if (context.pTargets[address].type != DataType::FLOAT64)
    {
        BabelParam::handleError("DataType mismatch in setParamFloat64");
        return;
    }
    *context.pTargets[address].paramPointer.float64Ptr = value;
}

void BabelParam::setParamBool(int address, bool value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamBool");
        return;
    }
    if (context.pTargets[address].type != DataType::BOOL)
    {
        BabelParam::handleError("DataType mismatch in setParamBool");
        return;
    }
    *context.pTargets[address].paramPointer.boolPtr = value;
}

void BabelParam::setParamChar(int address, char value)
{
    if (!validAddress(address))
    {
        BabelParam::handleError("Invalid address in setParamChar");
        return;
    }
    if (context.pTargets[address].type != DataType::ASCII)
    {
        BabelParam::handleError("DataType mismatch in setParamChar");
        return;
    }
    *context.pTargets[address].paramPointer.asciiPtr = value;
}

// =============================
//        Target Getters
// =============================
int8_t BabelParam::getTargetInt8(int address)
{
    Serial.println("getTargetInt8");
    if (!validAddress(address) || context.pTargets[address].type != DataType::INT8)
    {
        BabelParam::handleError("Invalid address or type in getTargetInt8");
        return 0;
    }
    return *context.pTargets[address].targetPointer.int8Ptr;
}

uint8_t BabelParam::getTargetUInt8(int address)
{
    Serial.println("getTargetUInt8");
    if (!validAddress(address) || context.pTargets[address].type != DataType::UINT8)
    {
        BabelParam::handleError("Invalid address or type in getTargetUInt8");
        return 0;
    }
    return *context.pTargets[address].targetPointer.uint8Ptr;
}

int32_t BabelParam::getTargetInt32(int address)
{
    Serial.println("getTargetInt32");
    if (!validAddress(address) || context.pTargets[address].type != DataType::INT32)
    {
        BabelParam::handleError("Invalid address or type in getTargetInt32");
        return 0;
    }
    return *context.pTargets[address].targetPointer.int32Ptr;
}

int64_t BabelParam::getTargetInt64(int address)
{
    Serial.println("getTargetInt64");
    if (!validAddress(address) || context.pTargets[address].type != DataType::INT64)
    {
        BabelParam::handleError("Invalid address or type in getTargetInt64");
        return 0;
    }
    return *context.pTargets[address].targetPointer.int64Ptr;
}

uint16_t BabelParam::getTargetFloat16(int address)
{
    Serial.println("getTargetFloat16");
    if (!validAddress(address) || context.pTargets[address].type != DataType::FLOAT16)
    {
        BabelParam::handleError("Invalid address or type in getTargetFloat16");
        return 0;
    }
    // Convert from float32 to float16
    float f32 = *context.pTargets[address].targetPointer.float16Ptr;
    return f32_to_f16(f32);
}

float BabelParam::getTargetFloat32(int address)
{
    Serial.println("getTargetFloat32");
    if (!validAddress(address) || context.pTargets[address].type != DataType::FLOAT32)
    {
        BabelParam::handleError("Invalid address or type in getTargetFloat32");
        return 0.0f;
    }
    return *context.pTargets[address].targetPointer.float32Ptr;
}

double BabelParam::getTargetFloat64(int address)
{
    Serial.println("getTargetFloat64");
    if (!validAddress(address) || context.pTargets[address].type != DataType::FLOAT64)
    {
        BabelParam::handleError("Invalid address or type in getTargetFloat64");
        return 0.0;
    }
    return *context.pTargets[address].targetPointer.float64Ptr;
}

bool BabelParam::getTargetBool(int address)
{
    Serial.println("getTargetBool");
    if (!validAddress(address) || context.pTargets[address].type != DataType::BOOL)
    {
        BabelParam::handleError("Invalid address or type in getTargetBool");
        return false;
    }
    return *context.pTargets[address].targetPointer.boolPtr;
}

char BabelParam::getTargetChar(int address)
{
    Serial.println("getTargetChar");
    if (!validAddress(address) || context.pTargets[address].type != DataType::ASCII)
    {
        BabelParam::handleError("Invalid address or type in getTargetChar");
        return '\0';
    }
    return *context.pTargets[address].targetPointer.asciiPtr;
}

// =============================
//      Param (current) Getters
// =============================
int8_t BabelParam::getParamInt8(int address)
{
    Serial.println("getParamInt8");
    if (!validAddress(address) || context.pTargets[address].type != DataType::INT8)
    {
        BabelParam::handleError("Invalid address or type in getParamInt8");
        return 0;
    }
    return *context.pTargets[address].paramPointer.int8Ptr;
}

uint8_t BabelParam::getParamUInt8(int address)
{
    Serial.println("getParamUInt8");
    if (!validAddress(address) || context.pTargets[address].type != DataType::UINT8)
    {
        BabelParam::handleError("Invalid address or type in getParamUInt8");
        return 0;
    }
    return *context.pTargets[address].paramPointer.uint8Ptr;
}

int32_t BabelParam::getParamInt32(int address)
{
    Serial.println("getParamInt32");
    if (!validAddress(address) || context.pTargets[address].type != DataType::INT32)
    {
        BabelParam::handleError("Invalid address or type in getParamInt32");
        return 0;
    }
    return *context.pTargets[address].paramPointer.int32Ptr;
}

int64_t BabelParam::getParamInt64(int address)
{
    Serial.println("getParamInt64");
    if (!validAddress(address) || context.pTargets[address].type != DataType::INT64)
    {
        BabelParam::handleError("Invalid address or type in getParamInt64");
        return 0;
    }
    return *context.pTargets[address].paramPointer.int64Ptr;
}

uint16_t BabelParam::getParamFloat16(int address)
{
    Serial.println("getParamFloat16");
    if (!validAddress(address) || context.pTargets[address].type != DataType::FLOAT16)
    {
        BabelParam::handleError("Invalid address or type in getParamFloat16");
        return 0;
    }
    // Convert from float32 to float16
    float f32 = *context.pTargets[address].paramPointer.float16Ptr;
    return f32_to_f16(f32);
}

float BabelParam::getParamFloat32(int address)
{
    Serial.println("getParamFloat32");
    if (!validAddress(address) || context.pTargets[address].type != DataType::FLOAT32)
    {
        BabelParam::handleError("Invalid address or type in getParamFloat32");
        return 0.0f;
    }
    return *context.pTargets[address].paramPointer.float32Ptr;
}

double BabelParam::getParamFloat64(int address)
{
    Serial.println("getParamFloat64");
    if (!validAddress(address) || context.pTargets[address].type != DataType::FLOAT64)
    {
        BabelParam::handleError("Invalid address or type in getParamFloat64");
        return 0.0;
    }
    return *context.pTargets[address].paramPointer.float64Ptr;
}

bool BabelParam::getParamBool(int address)
{
    Serial.println("getParamBool");
    if (!validAddress(address) || context.pTargets[address].type != DataType::BOOL)
    {
        BabelParam::handleError("Invalid address or type in getParamBool");
        return false;
    }
    return *context.pTargets[address].paramPointer.boolPtr;
}

char BabelParam::getParamChar(int address)
{
    Serial.println("getParamChar");
    if (!validAddress(address) || context.pTargets[address].type != DataType::ASCII)
    {
        BabelParam::handleError("Invalid address or type in getParamChar");
        return '\0';
    }
    return *context.pTargets[address].paramPointer.asciiPtr;
}
