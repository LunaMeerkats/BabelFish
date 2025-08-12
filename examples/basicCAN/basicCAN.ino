#include <Arduino.h>
#include <SPI.h>
#include <BabelFishCan.h>
#include <BabelFish.h>
#include <BabelParam.h>
#include "hardware/sync.h"

const uint8_t ModuleID = 0x00; // Change this to the module ID

volatile float core_temp = 0;
volatile float core_volt = 0;

SPIClassRP2040 SPI_0(spi0, 16, 17, 18, 19);

BabelTarget ParamPairs[2] = {
    {{.float32Ptr = NULL},
     {.float32Ptr = &core_volt},
     DataType::FLOAT32},
    {{.float32Ptr = NULL},
     {.float32Ptr = &core_temp},
     DataType::FLOAT32},
};
const uint8_t ParamPairsCount = 2;

mutex_t mutex_;

// Instantiate CAN
BabelCAN babelCan(&mutex_, &SPI_0, 17);
BabelParam babelParam(ParamPairs, ParamPairsCount);

void readInternals();
void handleRQT_can(const BabelMessage &msg);

void setup()
{
    // Initialise Serial for debugging
    Serial.begin(115200);
    unsigned long startTime = millis();
    const unsigned long timeout = 5000; // 5 seconds

    while (!Serial && (millis() - startTime < timeout))
    {
        ; // Wait for Serial or timeout
    }

    // Initialise the mutex
    mutex_init(&mutex_);
    Serial.println("Mutex Initialised.");

    if (!babelCan.initialise())
    {
        Serial.println("[Main] BabelCan init failed. Stopping...");
        while (1)
            ;
    }
    Serial.println("BabelCan Initialised.");
    bool handlerFailed = false;
    // Register handlers on Can
    if (!babelCan.registerHandler(MsgType::RQT, &handleRQT_can))
    {
        Serial.println("[Main] CAN RQT register failed!");
        handlerFailed = true;
    }
    Serial.println("Setup Complete.");
    pinMode(LED_BUILTIN, OUTPUT);
    // Await for UNC
}

void loop()
{
    // Poll for incoming messages

    babelCan.pollReceiveAndSend();
    delay(100);
    readInternals();
    delay(100);
}

void readInternals()
{
    digitalWrite(LED_BUILTIN, HIGH);
    core_temp = analogReadTemp();

    // Read the core voltage from adc3
    core_volt = analogRead(A3) * 3.3 / 65535;

    digitalWrite(LED_BUILTIN, LOW);
}

//----------------------------------------------
// RQT Handler
//----------------------------------------------
BabelMessage assemble_REQ(const BabelMessage &msg)
{
    float param = babelParam.getParamFloat32(msg.data[1]);
    uint8_t out[sizeof(param)];
    Serial.println(param);
    memcpy(out, &param, sizeof(param));
    uint8_t data[8] = {msg.data[0], msg.data[1], 0x00, out[3], out[2], out[1], out[0], (uint8_t)DataType::FLOAT32};
    BabelMessage responseMsg;
    responseMsg.type = MsgType::TLM;
    memcpy(responseMsg.data, data, sizeof(data));
    return responseMsg;
}

void handleRQT_can(const BabelMessage &msg)
{
    Serial.println("[Handler] RQT received.");

    // Extract the MID and PID bytes from the message
    uint8_t MID = msg.data[0];

    if (MID == ModuleID)
    {
        babelCan.sendMessage(assemble_REQ(msg));
    }
}