#include <Arduino.h>
#include <SPI.h>
#include <BabelFishCan.h>
#include <BabelFish.h>
#include <BabelParam.h>
#include "hardware/sync.h"


const uint8_t ModuleID = 0x00;

volatile float core_temp = 0;
volatile float core_volt = 0;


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
BabelUART babelUart_0(&mutex_, 13, 12, Serial1, 115200);
BabelUART babelUart_1(&mutex_, 9, 8, Serial2, 115200);
BabelParam babelParam(ParamPairs, ParamPairsCount);


void readInternals();
void handleRQT_U0(const BabelMessage &msg);
void handleRQT_U1(const BabelMessage &msg);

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

  bool handlerFailed = false;
  // Register handlers on Can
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

  Serial.println("Setup Complete.");
  // Await for UNC 
}


void loop()
{
  // Poll for incoming messages
  babelUart_0.pollReceiveAndSend();
  babelUart_1.pollReceiveAndSend();
  delay(100);
  readInternals();
}


void readInternals(){
  core_temp = analogReadTemp();

  // Read the core voltage from adc3
  core_volt = analogRead(A3) * 3.3 / 65535;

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