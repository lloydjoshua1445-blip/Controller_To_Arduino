#include <Arduino.h>

// 433 MHz transmitter
const int RF_TX = 4;

// Joystick connections
const int JOYSTICK_X = 34;
const int JOYSTICK_Y = 35;

// Read joystick and convert to 0-254
uint8_t readJoystick(int pin) {
    int value = analogRead(pin);

    int output = map(value, 0, 4095, 0, 254);

    // Dead zone around joystick center
    if (abs(output - 127) < 12) {
        output = 127;
    }

    return constrain(output, 0, 254);
}

// Transmit a bit
// 0 = 500 us HIGH
// 1 = 1500 us HIGH
// Each bit ends with 500 us LOW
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

// Send a complete 32-bit packet
void sendPacket(uint32_t packet) {
    // Synchronization gap
    digitalWrite(RF_TX, LOW);
    delayMicroseconds(10000);

    for (int i = 31; i >= 0; i--) {
        sendBit((packet >> i) & 1);
    }

    digitalWrite(RF_TX, LOW);
}

void setup() {
    Serial.begin(9600);

    pinMode(RF_TX, OUTPUT);
    digitalWrite(RF_TX, LOW);

    pinMode(JOYSTICK_X, INPUT);
    pinMode(JOYSTICK_Y, INPUT);

    analogReadResolution(12);

    Serial.println("ESP32 Transmitter Ready");
}

void loop() {
    uint8_t throttle = readJoystick(JOYSTICK_Y);
    uint8_t steering = readJoystick(JOYSTICK_X);

    uint8_t marker = 0xA5;
    uint8_t checksum = marker ^ throttle ^ steering;

    uint32_t packet =
        ((uint32_t)marker << 24) |
        ((uint32_t)throttle << 16) |
        ((uint32_t)steering << 8) |
        checksum;

    // Send packet
    sendPacket(packet);

    // Display joystick readings
    Serial.print("Throttle: ");
    Serial.print(throttle);

    Serial.print(" | Steering: ");
    Serial.println(steering);

    delay(50);
}