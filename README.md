\#ESP32 Phone-Controlled LED System



\##Project Overview



This project demonstrates a complete IoT system using the ESP32 microcontroller. The system allows a user to control LEDs from a mobile phone via WiFi using a web interface.



The project integrates:



\* WiFi connectivity (ESP32 as a station)

\* Embedded web server

\* Digital GPIO control

\* PWM (Pulse Width Modulation)

\* FreeRTOS task management



\---



\##Objectives



\* Connect ESP32 to a WiFi network

\* Host a web server on the ESP32

\* Control LEDs from a phone browser

\* Implement multiple operating modes:



&#x20; \* Mode 1: Digital alternating LEDs

&#x20; \* Mode 2: PWM LED fading

&#x20; \* OFF: Stop all activity



\---



\##System Architecture



Phone (Browser)

↓

WiFi Network (Hotspot)

↓

ESP32 (Web Server + Logic)

↓

GPIO / PWM Signals

↓

LED Outputs



\---



\##Hardware Requirements



\* ESP32 Development Board

\* 2 × LEDs

\* 2 × Resistors (220Ω recommended)

\* Breadboard \& jumper wires



\###Wiring



| Component | ESP32 Pin |

| --------- | --------- |

| LED1      | GPIO 2    |

| LED2      | GPIO 4    |



\* LED long leg → GPIO (via resistor)

\* LED short leg → GND



\---



\##Software Stack



\* ESP-IDF Framework

\* FreeRTOS (built-in)

\* ESP HTTP Server

\* LEDC PWM Driver



\---



\##WiFi Connection Flow



1\. Initialize NVS (memory for WiFi calibration)

2\. Initialize network interface (TCP/IP stack)

3\. Create event loop (event-driven system)

4\. Initialize WiFi driver

5\. Register event handlers

6\. Configure SSID and password

7\. Start WiFi

8\. Connect to network

9\. Receive IP address



\---



\##Event-Driven Design



The system reacts to events instead of polling:



| Event        | Action             |

| ------------ | ------------------ |

| WiFi Start   | Connect to network |

| Disconnected | Retry connection   |

| Got IP       | Start web server   |



\---



\##Web Interface



The ESP32 hosts a simple web page with buttons:



\* Mode 1 (Digital)

\* Mode 2 (PWM)

\* OFF



Access via:



http://<ESP32\_IP\_ADDRESS>/



\---



\## Operating Modes



\### Mode 1: Digital Alternating



\* LED1 ON, LED2 OFF

\* Then LED1 OFF, LED2 ON

\* Repeats every 500 ms



\### Mode 2: PWM Fading



\* LED2 brightness increases and decreases smoothly

\* Uses hardware PWM (LEDC)



\###  OFF Mode



\* Stops all running tasks

\* Turns both LEDs OFF



\---



\##  FreeRTOS Task Design



Each mode runs as a separate task:



\* mode1\_task → Digital blinking

\* mode2\_task → PWM fading



A global task handle is used to:



\* Stop previous mode

\* Prevent multiple tasks running simultaneously



\---



\## PWM (Pulse Width Modulation)



PWM controls brightness by varying duty cycle:



\* 0 → OFF

\* 255 → Fully ON



The ESP32 uses the LEDC hardware module for efficient PWM generation.



\---



\## Testing Procedure



1\. Flash code to ESP32



2\. Open serial monitor



3\. Note IP address



4\. Connect phone to same WiFi



5\. Open browser:



&#x20;  http://<IP\_ADDRESS>/



6\. Test buttons:



&#x20;  \* Mode 1 → Alternating LEDs

&#x20;  \* Mode 2 → PWM fading

&#x20;  \* OFF → LEDs off



\---



\## ⚠️ Common Issues



| Issue               | Cause               | Fix                |

| ------------------- | ------------------- | ------------------ |

| Cannot connect WiFi | Wrong SSID/password | Verify credentials |

| Disconnect loop     | Hotspot settings    | Use 2.4GHz, WPA2   |

| Page not loading    | Wrong IP            | Use correct IP     |

| LED not working     | Wiring issue        | Check connections  |



\---



\## Key Concepts Learned



\* Event-driven programming

\* Embedded web servers

\* WiFi networking on microcontrollers

\* GPIO control

\* PWM for analog-like control

\* Task scheduling with FreeRTOS



\---



\## Future Improvements



\* Add slider for PWM control

\* Create mobile app instead of browser

\* Add sensor input (e.g., sound sensor KY-037)

\* Implement MQTT for cloud communication

\* Improve UI design (HTML/CSS/JS)



\---



\## Final Insight



This project demonstrates how embedded systems integrate:



\* Hardware control

&#x20; n- Networking

\* Software architecture



It is a foundational step toward building real-world IoT systems.



\---



\##Author



Obed Kirui

Video Link :https://youtube.com/shorts/eXgQo4FXuy8?si=5UVNBOo-SbuON5Eg



\---



\##Conclusion



I built a complete IoT system where a phone communicates with a microcontroller to control physical hardware in real time.



This is the core idea behind smart devices, home automation, and industrial IoT systems.



