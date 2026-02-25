const int pwmPin = D0;
const int freq = 150000;
const int ledcChannel = 0;
const int resolution = 8; // 8-bit resolution (0-255)

void setup() {
	// pinMode(D0, OUTPUT);
	Serial.begin(115200);
	ledcAttach(pwmPin, freq, resolution);
}

void loop() {
	// Set duty cycle (0-255)
	ledcWrite(pwmPin, 127);
}
