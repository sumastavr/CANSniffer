#include <Arduino.h>

#include <M5Unified.h>
#include <mcp_can.h>
#include "m5_logo.h"

// Please add MCP_CAN_LIB to your library first........
// MCP_CAN_LIB file in M5stack lib examples -> modules -> COMMU ->
// MCP_CAN_lib.rar

/**
 * variable for loop
 */

byte data[8] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07};

/**
 * variable for CAN
 */
long unsigned int rxId;
unsigned char len = 0;
unsigned char rxBuf[8];
char msgString[128];  // Array to store serial string

#define CAN0_INT GPIO_NUM_2  // Set INT to pin 2
MCP_CAN CAN0 (GPIO_NUM_27);    // Set CS to pin 10

void init_can();
void test_can();
void addLine(String text);

void setup()
{
    M5.begin();
    M5.Power.begin();
    Serial.begin(115200);
    Serial2.begin(115200, SERIAL_8N1, 16, 17);

    //M5.Lcd.pushImage(0, 0, 320, 240, (uint16_t *)gImage_logoM5);
    delay(500);
    M5.Lcd.setTextColor(WHITE);
    // M5.Lcd.setTextSize(1);

    init_can();
    Serial.println("Test CAN...");
}

void loop()
{
  /*
    if (M5.BtnA.wasPressed()) {
        M5.Lcd.clear();
        M5.Lcd.printf("CAN Test A!\n");
        M5.Lcd.pushImage(0, 0, 320, 240, (uint16_t *)gImage_logoM5);
        init_can();
        Serial.println("Test CAN...");
    }
    */
    test_can();
    M5.update();
}

void init_can()
{
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(0, 10);
    //M5.Lcd.pushImage(0, 0, 320, 240, (uint16_t *)gImage_logoM5);
    delay(500);

    M5.Lcd.printf("CAN Test A!\n");
    M5.Lcd.printf("Receive first, then testing for sending function!\n");

    // Initialize MCP2515 running at 16MHz with a baudrate of 500kb/s and the
    // masks and filters disabled.
    if (CAN0.begin(MCP_ANY, CAN_1000KBPS, MCP_8MHZ) == CAN_OK)
        Serial.println("MCP2515 Initialized Successfully!");
    else
        Serial.println("Error Initializing MCP2515...");

    CAN0.setMode(MCP_NORMAL);  // Set operation mode to normal so the MCP2515
                               // sends acks to received data.

    pinMode(CAN0_INT, INPUT);  // Configuring pin for /INT input

    Serial.println("MCP2515 Library Receive Example...");
}

void test_can()
{
    if (!digitalRead(CAN0_INT))  // If CAN0_INT pin is low, read receive buffer
    {   
        /*
        byte sndStat = CAN0.sendMsgBuf(0x100, 0, 8, data);
        if (sndStat == CAN_OK) {
            Serial.println("Message Sent Successfully!");
            //M5.Lcd.printf("Message Sent Successfully!\n");
        } else {
            Serial.println("Error Sending Message...");
            //M5.Lcd.printf("Error Sending Message...\n");
        }
        */
        CAN0.readMsgBuf(&rxId, &len,
                        rxBuf);  // Read data: len = data length, buf = data byte(s)

        if ((rxId & 0x80000000) == 0x80000000)  // Determine if ID is standard (11 bits) or extended
                                                // (29 bits)
            sprintf(msgString, "Extended ID: 0x%.8lX  DLC: %1d  Data:", (rxId & 0x1FFFFFFF), len);
        else
            sprintf(msgString, "Standard ID: 0x%.3lX       DLC: %1d  Data:", rxId, len);

        Serial.print(msgString);
        //M5.Lcd.printf(msgString);
        String msg = "ID: " + String(rxId, HEX) + " Data:";

        for (int i = 0; i < len; i++) {
          msg += " " + String(rxBuf[i], HEX);
        }

        addLine(msg);   // Display received CAN message on LCD
        if ((rxId & 0x40000000) == 0x40000000) {  // Determine if message is a remote request frame.
            sprintf(msgString, " REMOTE REQUEST FRAME");
            Serial.print(msgString);
        } else {
            for (byte i = 0; i < len; i++) {
                sprintf(msgString, " 0x%.2X", rxBuf[i]);
                Serial.print(msgString);
                //M5.Lcd.printf(msgString);
            }
        }
        M5.Lcd.printf("\n");
        Serial.println();


    }  
}

// Parameters for scrolling
#define LINE_HEIGHT 12        // Approximate height of a text line in pixels
#define MAX_LINES 20          // Number of lines that fit on screen (320px height / 16px each)
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

String lines[MAX_LINES];      // Store currently visible lines
int lineIndex = 0;            // Index for the next line to add

void addLine(String text) {
  long tagTime = micros();
  text = String(tagTime)+" uS: "+text;
  // Scroll lines if we have too many
  if (lineIndex < MAX_LINES) {
    lines[lineIndex] = text;
    lineIndex++;
  } else {
    // Shift all lines up by one
    for (int i = 1; i < MAX_LINES; i++) {
      lines[i - 1] = lines[i];
    }
    lines[MAX_LINES - 1] = text;
  }

  // Redraw the screen
  M5.Lcd.fillScreen(BLACK);
  for (int i = 0; i < lineIndex; i++) {
    M5.Lcd.setCursor(0, i * LINE_HEIGHT);
    M5.Lcd.print(lines[i]);
  }
}