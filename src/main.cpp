
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// Joystick configuration
const int JOYSTICK_Y = 35;
const int CENTER = 1770;
const int DEADZONE = 100;
const int FULL_UP = 4095;

// Wireless channel
const int WIFI_CHANNEL = 1;

// Broadcast address for initial testing
uint8_t receiverAddress[] = {
    0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF
};

// Data packet
struct ControlPacket {
    uint8_t throttle;
};

ControlPacket packet;

// Average joystick readings
int readJoystick() {
    long total = 0;

    for (int i = 0; i < 16; i++) {
        total += analogRead(JOYSTICK_Y);
    }

    return total / 16;
}

// Convert ADC reading to PWM
uint8_t getThrottle(int value) {
    int start = CENTER + DEADZONE;

    if (value <= start) {
        return 0;
    }

    int pwm = map(value, start, FULL_UP, 0, 255);

    return constrain(pwm, 0, 255);
}

void setup() {
    Serial.begin(115200);

    // Configure joystick ADC
    pinMode(JOYSTICK_Y, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(JOYSTICK_Y, ADC_11db);

    // Enable ESP32 wireless radio
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    // Set wireless channel
    esp_wifi_set_channel(
        WIFI_CHANNEL,
        WIFI_SECOND_CHAN_NONE
    );

    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW initialization failed!");
        while (true) {
            delay(1000);
        }
    }

    // Configure receiver
    esp_now_peer_info_t peerInfo = {};

    memcpy(peerInfo.peer_addr,
           receiverAddress, 6);

    peerInfo.channel = WIFI_CHANNEL;
    peerInfo.encrypt = false;
    peerInfo.ifidx = WIFI_IF_STA;

    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add receiver!");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("ESP-NOW controller ready!");

    Serial.print("Controller MAC: ");
    Serial.println(WiFi.macAddress());

    // Require zero throttle at startup
    Serial.println("Release joystick to arm.");

    while (getThrottle(readJoystick()) != 0) {
        delay(50);
    }

    Serial.println("Controller armed.");
}

void loop() {

    int joystick = readJoystick();

    packet.throttle = getThrottle(joystick);

    // Send throttle wirelessly
    esp_err_t result = esp_now_send(
        receiverAddress,
        (uint8_t *)&packet,
        sizeof(packet)
    );

    // Serial debugging
    Serial.print("ADC: ");
    Serial.print(joystick);

    Serial.print(" | PWM: ");
    Serial.print(packet.throttle);

    Serial.print(" | TX: ");

    if (result == ESP_OK) {
        Serial.println("Queued");
    } else {
        Serial.println("Error");
    }

    delay(20);
}
