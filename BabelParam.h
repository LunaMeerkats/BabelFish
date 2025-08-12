#ifndef BABEL_PARAM_H
#define BABEL_PARAM_H
#pragma once

#include <cstdint>
#include "BabelFish.h"


// Forward-declare our internal struct so BabelParam_init can use it
struct BabelTarget;

/**
 * @brief A union representing the pointer to a "target" or "param."
 */
union ParamPointer
{
    volatile int8_t*   int8Ptr;
    volatile uint8_t*  uint8Ptr;
    volatile int32_t*  int32Ptr;
    volatile int64_t*  int64Ptr;
    volatile float*    float32Ptr;
    volatile double*   float64Ptr;
    volatile float* float16Ptr;  // For half-precision floats (16-bit) gets converted to float16
    volatile bool*     boolPtr;
    volatile char*     asciiPtr;
};

/**
 * @brief Represents a pair of pointers (target + param) and the DataType
 */
struct BabelTarget
{
    ParamPointer targetPointer;
    ParamPointer paramPointer;
    DataType     type;
};

class BabelParam
{
public:
    /**
     * @brief A context struct that holds your pointer to BabelTarget array + its size
     */
    struct Context
    {
        BabelTarget* pTargets;
        uint8_t      numTargets;
    };
    BabelParam(BabelTarget* pArray, uint8_t arraySize);
    // Initialize BabelParam by passing your BabelTarget array

    // -------------------------
    // Setters
    // -------------------------
    void setTargetInt8   (int address, int8_t value);
    void setTargetUInt8  (int address, uint8_t value);
    void setTargetInt32  (int address, int32_t value);
    void setTargetInt64  (int address, int64_t value);
    void setTargetFloat16(int address, uint16_t value);
    void setTargetFloat32(int address, float value);
    void setTargetFloat64(int address, double value);
    void setTargetBool   (int address, bool value);
    void setTargetChar   (int address, char value);

    void setParamInt8   (int address, int8_t value);
    void setParamUInt8  (int address, uint8_t value);
    void setParamInt32  (int address, int32_t value);
    void setParamInt64  (int address, int64_t value);
    void setParamFloat16(int address, uint16_t value);
    void setParamFloat32(int address, float value);
    void setParamFloat64(int address, double value);
    void setParamBool   (int address, bool value);
    void setParamChar   (int address, char value);

    // -------------------------
    // Target Getters
    // -------------------------
    int8_t   getTargetInt8   (int address);
    uint8_t  getTargetUInt8  (int address);
    int32_t  getTargetInt32  (int address);
    int64_t  getTargetInt64  (int address);
    uint16_t getTargetFloat16(int address);
    float    getTargetFloat32(int address);
    double   getTargetFloat64(int address);
    bool     getTargetBool   (int address);
    char     getTargetChar   (int address);

    // -------------------------
    // Param (current) Getters
    // -------------------------
    int8_t   getParamInt8   (int address);
    uint8_t  getParamUInt8  (int address);
    int32_t  getParamInt32  (int address);
    int64_t  getParamInt64  (int address);
    uint16_t getParamFloat16(int address);
    float    getParamFloat32(int address);
    double   getParamFloat64(int address);
    bool     getParamBool   (int address);
    char     getParamChar   (int address);

private:
    Context context;
    bool validAddress(int address);
    void handleError(const char* msg);
    
    // Floating point conversion functions
    float f16_to_f32(unsigned short ip);
    unsigned short f32_to_f16(float ip);
    unsigned int as_uint(const float x);
    float as_float(const unsigned int x);
};

#endif // BABEL_PARAM_H