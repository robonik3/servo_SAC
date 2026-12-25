# ESP32 Secure Access Servo Controller

## Project overview
The Secure ESP32 Servo Controller reads a servo control request sent by a Python client on a computer (also included in the repository) through WiFi. Both the client and the ESP32 combine their shared secret key with the Unix timestamp to create a hash using SHA-256. The ESP32 sets the servo to 90 degrees only if the hash it computes is identical to the JSON hash sent over the server by the Python client. 

## Repository Structure
Computer Python client code: python_client.py
ESP32 authentication firmware: servo_SAC.ino
Hardware design: hardware/SAC_schematic/SAC_schematic.png for a visual representation of the electrical design on GitHub, though raw KiCAD files are also in the hardware folder that can be viewed and edited in KiCAD. 

## Motivation
I created this project to learn more about the intersection of cybersecurity and robotics. This project was meant to show how robotic mechanisms like servos could be secured against unauthorized commands. This is useful in applications of robotics where an unauthorized command could harm lives or important systems crucial to day to day life. 

## System architecture
The Python client combines the timestamp and secret key and creates a SHA-526 hash with this combined payload, sending it over the server to the ESP32. The ESP32 calculates the expected hash and verifies the received hash, moving the servo if it is correct. 
```mermaid
flowchart TB
 A["Laptop / Computer<br/>Python Client"]
    B["ESP32<br/>HTTP Server"]
    C{"SHA-256 Hash<br/>Verification"}
    D["GPIO18<br/>Servo Control Signal"]
    E["Reject Request"]
    F["SG90 Servo"]


    A -->|"Wi-Fi: HTTP POST<br/>Hash of Timestamp + Key"| B
    B --> C
    C -->|"Valid Hash"| D
    C -->|"Invalid Hash"| E
    D --> F
    E --> G["HTTP POST:<br/>INVALID_AUTHENTICATION_HASH"]
    F --> H["Servo moves to 90°<br/>for 3 seconds, then 0°"]
    H --> I["HTTP POST:<br/>ACCESS_GRANTED"]
    G --> A
    I --> A
```

## Hardware design
### Components:
- ESP32
- Breadboard
- SG90 Servo
- Laptop w/ USB-Mini
- 5V Adapter
- Screw Terminal
- Jumper Wires

### KiCAD Circuit Schematic:

![Secure Servo Access Controller KiCAD Schematic](Hardware/SAC_schematic/SAC_schematic.png)

I used a +5V adapter and screw terminal to power the servo as the ESP32’s +5V was not enough to move the servo. The ESP32 is powered through its USB-Mini connection with my computer. All components share a common ground, and the servo’s signal pin is connected directly to the servo without any relays to ensure reliability and compact design. All components are connected through a breadboard for my initial design, with plans to create a PCB using my schematic above. 

## Software architecture
Explain the firmware, Python client, communication protocol, and authentication implementation.
The computer issues a HTTP POST request over WIFI to the ESP32’s server to set it to 90 degrees using the python client. The command includes the hash the client calculated using SHA-256 authentication of the combination of the Unix timestamp and secret key. The ESP32 receives the timestamp and hash, and calculates its own SHA-256 hash with its secret key and the received timestamp to ensure the command is authentic and not from a client with an incorrect key. If the received hash is correct, the ESP32 sends an “ACCESS GRANTED” message to the client and sends a signal to set the servo to 90 degrees for 3 seconds. If not, the ESP32 does not signal the servo and instead returns “INVALID AUTHENTICATION HASH” or “HTTP Error 400: Missing Body” if no plaintext was received. 

## Security considerations
The authentication works against invalid servo commands that have incorrect secret keys, ensuring that only clients with completely correct secret keys can access the servo. However, there is limited protection against replay vulnerabilities and packet injection, both of which I plan to resolve in the future. 

## Testing and results
I initially planned to use a relay as a switch for a higher voltage electric lock, but it was not needed due to my switch to a 5V servo instead. This servo would allow this circuit to be incorporated into larger scale robotic designs. I also initially used the ESP32 to power the servo, but it didn’t output enough to move the servo to 90 degrees, so I instead opted for a 5V adapter and screw terminal to power it sufficiently. 
The Python client sent its hash of the timestamp and secret key over wifi to the ESP32 and received “ACCESS GRANTED” from the ESP32 after it confirmed that the hash received was equal to the hash that was calculated. The ESP32 also turned the servo to the 90 degree position for 3 seconds before turning back to 0 to confirm the servo motion. When another attempt was made with a secret key that had only its first character changed, the ESP32 sent “INVALID AUTHENTICATION HASH” over the server without moving the servo, proving that it was protected from invalid keys. 

## Future improvements
In the future, I plan to add more cybersecurity features to protect against replay vulnerabilities by generating one time tokens, as well as encryption to mitigate network packet injection. I also plan to add more electrical and mechanical components to test if these strategies can work on a large-scale robotic mechanism, as well as reliability components like capacitors. Creating a more complicated robot will also require me to turn my schematic into a PCB to create a more compact design. Additionally, I plan to conduct extensive red team testing on this mechanism to ensure it cannot be controlled through any unauthorized means. 


