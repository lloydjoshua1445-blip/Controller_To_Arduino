#include <nRF24L01.h>
#include <SPI.h>
#include <RF24.h>

RF24 radio(4, 5);  // CE, CSN
const byte address[6] = "00001";

struct Data {
  int16_t throttle;
  int16_t steering;
};

Data data;

const int joystickX = 34;
const int joystickY = 35;

void setup() {
  Serial.begin(115200);

  radio.begin();
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_LOW);
  radio.stopListening();

  data.throttle = 0;
  data.steering = 0;
}

void loop() {
  int x = analogRead(joystickX);
  int y = analogRead(joystickY);

  data.steering = map(x, 0, 4095, -255, 255);
  data.throttle = map(y, 0, 4095, 255, -255);

  // Joystick dead zone
  if (abs(data.steering) < 25) data.steering = 0;
  if (abs(data.throttle) < 25) data.throttle = 0;

  radio.write(&data, sizeof(data));

  delay(20);
}