#include <Arduino.h>

const byte RF_TX = 17;

// Left joystick
const byte LEFT_X = 34;
const byte LEFT_Y = 35;

// Right joystick
const byte RIGHT_X = 32;
const byte RIGHT_Y = 33;

void sendBit(bool bitValue) {
    digitalWrite(RF_TX, HIGH);

    if (bitValue) {
        delayMicroseconds(1500);
    } else {
        delayMicroseconds(500);
    }

    digitalWrite(RF_TX, LOW);
    delayMicroseconds(500);
}

void sendByte(byte value) {
    for (int i = 7; i >= 0; i--) {
        sendBit((value >> i) & 1);
    }
}

void sendPacket(byte throttle, byte roll,
                byte pitch, byte yaw) {

    byte marker = 0xA5;
    byte checksum = marker ^ throttle ^
                    roll ^ pitch ^ yaw;

    // Start pulse
    digitalWrite(RF_TX, HIGH);
    delayMicroseconds(5000);
    digitalWrite(RF_TX, LOW);
    delayMicroseconds(1000);

    sendByte(marker);
    sendByte(throttle);
    sendByte(roll);
    sendByte(pitch);
    sendByte(yaw);
    sendByte(checksum);
}

byte centeredAxis(int value) {
    value = constrain(value, 0, 4095);
    return map(value, 0, 4095, 0, 255);
}

void setup() {
    Serial.begin(115200);

    pinMode(RF_TX, OUTPUT);
    digitalWrite(RF_TX, LOW);

    analogReadResolution(12);
}

void loop() {
    int leftX = analogRead(LEFT_X);
    int leftY = analogRead(LEFT_Y);
    int rightX = analogRead(RIGHT_X);
    int rightY = analogRead(RIGHT_Y);

    byte throttle = map(leftY, 4095, 0, 0, 255);
    byte yaw = centeredAxis(leftX);
    byte roll = centeredAxis(rightX);
    byte pitch = map(rightY, 4095, 0, 0, 255);

    sendPacket(throttle, roll, pitch, yaw);

    delay(30);
}