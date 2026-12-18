# Smart Flood Detection and Early Warning System

## About the Project
The Smart Flood Detection and Early Warning System is an IoT-based prototype designed to monitor water levels and detect rainfall using sensors. An ESP32 microcontroller processes the sensor readings and provides visual and audible alerts based on predefined water-level conditions.

## Components Used
- ESP32 Development Board
- Ultrasonic Sensor (HC-SR04)
- Rain Sensor
- LEDs (Green, Yellow and Red)
- Buzzer
- Breadboard and Jumper Wires

## Working Principle
The ultrasonic sensor measures the distance between the sensor and the water surface, while the rain sensor detects rainfall. The ESP32 processes these readings and indicates the water-level condition through LEDs. The buzzer activates only when the water level reaches the predefined danger threshold.

## Software Requirements
- Arduino IDE
- ESP32 Board Support Package
- ESP32 Wi-Fi and WebServer libraries (for the dashboard version)

## How to Run
1. Install the Arduino IDE and configure ESP32 board support.
2. Open the project source code in Arduino IDE.
3. Select the appropriate ESP32 board and port.
4. Connect the hardware according to the pin configuration in the code.
5. Upload the program to the ESP32.

## Limitations
- Sensor readings may vary depending on environmental conditions and sensor positioning.
- The system uses predefined water-level thresholds.
- The mobile dashboard, if implemented, requires a connection to the ESP32 Wi-Fi access point.

