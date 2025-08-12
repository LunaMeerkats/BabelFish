#include <Arduino.h>
#include <SPI.h>
#include <BabelFishUart.h>
#include <BabelFishCan.h>
#include <BabelFish.h>
#include <BabelParam.h>
#include "hardware/sync.h"

static const uint8_t ModuleID = 0x01;

// CORE Pico Data
volatile float core_temp = 0;
volatile float core_volt = 10.1;

SPIClassRP2040 SPI_0(spi0, 16, 17, 18, 19);

//----------------------------------------------
// 2) Define the BabelTarget array
//----------------------------------------------
BabelTarget ParamPairs[2] = {
    {{.float32Ptr = NULL},
     {.float32Ptr = &core_volt},
     DataType::FLOAT32},
    {{.float32Ptr = NULL},
     {.float32Ptr = &core_temp},
     DataType::FLOAT32},
};

//----------------------------------------------
// 3) Number of BabelTargets
//----------------------------------------------
const uint8_t ParamPairsCount = 2;


//Mutexes must be handled

mutex_t mutex_;

//----------------------------------------------
// 5) Define the BabelFish transports
//----------------------------------------------

// Instantiate BabelUART on Serial1
BabelUART babelUart_0(&mutex_, 13, 12, Serial1, 115200);
BabelUART babelUart_1(&mutex_, 9, 8, Serial2, 115200);
BabelCAN babelCan(&mutex_, &SPI_0, 17);
BabelParam babelParam(ParamPairs, ParamPairsCount);
//----------------------------------------------
// 6) Forward declarations
//----------------------------------------------
void handleRQT_U0(const BabelMessage &msg);
void handleRQT_U1(const BabelMessage &msg);
void handleRQT_can(const BabelMessage &msg);

//----------------------------------------------
// Arduino setup()(core0)
//----------------------------------------------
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
  Serial.println("BabelParam Initialised.");
 
  init_mutex(&mutex_);
  Serial.println("Mutex Initialised.");

  // Initialise BabelUART 0
  if (!babelUart_0.initialise())
  {
    Serial.println("[Main] BabelUART 0 init failed. Stopping...");
    while (1)
      ;
  }
  Serial.println("BabelUART 0 Initialised.");

  // Initialise BabelUART 1
  if (!babelUart_1.initialise())
  {
    Serial.println("[Main] BabelUART 1 init failed. Stopping...");
    while (1)
      ;
  }
  Serial.println("BabelUART 1 Initialised.");

  // Initialise BabelUART
  if (!babelCan.initialise())
  {
    Serial.println("[Main] BabelCan init failed. Stopping...");
    while (1)
      ;
  }
  Serial.println("BabelCan Initialised.");

  bool handlerFailed = false;

  // Register handlers on UART 0
  if (!babelUart_0.registerHandler(MsgType::RQT, &handleRQT_U0))
  {
    Serial.println("[Main] UART 0 RQT register failed!");
    handlerFailed = true;
  }

  // Register handlers on UART 1
  if (!babelUart_1.registerHandler(MsgType::RQT, &handleRQT_U1))
  {
    Serial.println("[Main] UART 1 RQT register failed!");
    handlerFailed = true;
  }

  // Register handlers on Can
  if (!babelCan.registerHandler(MsgType::RQT, &handleRQT_can))
  {
    Serial.println("[Main] CAN RQT register failed!");
    handlerFailed = true;
  }

  if (handlerFailed)
  {
    Serial.println("[Main] Failed to register 1 or more handler(s).");
    while (true)
      ;
  }
  else
  {
    Serial.println("Handlers Registered.");
  }

  Serial.println("Setup Complete.");
  // Send WHO
}

//----------------------------------------------
// Arduino loop() (core0)
//----------------------------------------------
void loop()
{
  // Poll for incoming messages
  babelUart_0.pollReceiveAndSend();
  babelUart_1.pollReceiveAndSend();
  babelCan.pollReceiveAndSend();
  // Serial.println("Updating");
  delay(100);
  float value = analogReadTemp();
  babelParam.setParamFloat32(1, value);
  Serial.print("Core Temp: ");
  Serial.println(value);
  delay(2000);
}


//----------------------------------------------
// RQT Handler
//----------------------------------------------
BabelMessage assemble_REQ(const BabelMessage &msg)
{
  float param = babelParam.getParamFloat32(msg.data[0]);
  uint8_t out[sizeof(param)];
  Serial.println(param);
  memcpy(out, &param, sizeof(param));
  uint8_t data[8] = {msg.data[0], msg.data[1], 0x00, out[3], out[2], out[1], out[0], (uint8_t)DataType::FLOAT32};
  BabelMessage responseMsg;
  responseMsg.type = MsgType::TLM;
  memcpy(responseMsg.data, data, sizeof(data));
  return responseMsg;
}

void handleRQT_U0(const BabelMessage &msg)
{
  Serial.println("[Handler] RQT received.");

  // Extract the MID and PID bytes from the message
  uint8_t MID = msg.data[0];
  uint8_t PID = msg.data[1];

  if (MID == ModuleID)
  {
    babelUart_0.sendMessage(assemble_REQ(msg));
  }
}

void handleRQT_U1(const BabelMessage &msg)
{
  Serial.println("[Handler] RQT received.");

  // Extract the MID and PID bytes from the message
  uint8_t MID = msg.data[0];
  uint8_t PID = msg.data[1];

  if (MID == ModuleID)
  {
    babelUart_1.sendMessage(assemble_REQ(msg));
  }
}

void handleRQT_can(const BabelMessage &msg)
{
  Serial.println("[Handler] RQT received.");

  // Extract the MID and PID bytes from the message
  uint8_t MID = msg.data[0];
  uint8_t PID = msg.data[1];

  if (MID == ModuleID)
  {
    babelCan.sendMessage(assemble_REQ(msg));
  }
}