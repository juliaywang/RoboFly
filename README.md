
# RoboFly

RoboFly is an interactive robotic fly that becomes increasingly anxious as people approach it. An ultrasonic sensor acts as its eyes, two servo motors flap its wings, and a ESP32s wirelessly communicate to control the fly and to display its anxiety level for the viewer. 

Our goal is to combine 3D printing and physical computing to utilize everything we have learned in COMS3930 Creative Embedded Systems. Read more about our process here: [Blog Post](https://app.notion.com/p/Final-Project-Robotic-Fly-43ad5c8d2dcb802d86d8eebd52f4df48?source=copy_link)

![RoboFly](RoboFly.gif)

## Disclaimer

During testing, the fly board's ultrasonic sensor circuit experienced an electrical fault.
Two distance sensors seemed to overheat after being powered, and a jumper wire near the ESP32's
header melted a bit. Both sensors stopped returning distance readings ("no echo") afterward and
are potentially damaged. As a result, we implemented a demo within the code that simulated different
distance readings instead. 


## How does it work?

- **ESP32 #1 (Fly Controller):** Reads the ultrasonic distance sensor, calculates an anxiety level from 0–100%, and controls the two servo motors. As someone approaches the fly, its wings flap faster.
- **ESP32 #2 (Anxiety Monitor):** Receives distance and anxiety data through ESP-NOW and displays the information on its built-in screen.
Both ESP32s are powered through USB connections to laptops in our prototype.

![Dashboard](dashboard.gif)

## Materials

| Component | Quantity |
| --- | --- |
| LilyGO TTGO T-Display ESP32 | 2 |
| HC-SR04 ultrasonic distance sensor | 1 |
| SG90 servo motor | 2 |
| Breadboard | 1 |
| Resistors | 2 |
| Male-to-female jumper wires | 6 |
| Male-to-male jumper wires | 8 |
| USBC-USBC cables | 2 |
| Custom 3D-printed enclosure | 1 |
| Lightweight DIY wings | 2 |

## Circuit Diagram

![Fritzing Circuit Diagram](Robotic_Fly_Preview.png)

[Download the editable Fritzing diagram](Robotic_Fly.fzz)

### More wiring resources

| Component | Breadboard Hole | Connection |
| --- | --- | --- |
| HC-SR04 VCC | A14 | 5V |
| HC-SR04 TRIG | A15 | GPIO 26 |
| HC-SR04 ECHO | A16 | Voltage divider |
| HC-SR04 GND | A17 | GND |
| ESP32 5V | B14 | Power |
| ESP32 GPIO 26 | B15 | TRIG |
| ESP32 GPIO 27 | D20 | Divided ECHO |
| ESP32 GND | B18 | Common ground |
| ESP32 GPIO 25 | A24 | Left wing signal |
| ESP32 GPIO 33 | A25 | Right wing signal |
| 1 kΩ resistor | B16 to B20 | Voltage divider |
| 1.5 kΩ resistor | C20 to E18 | Voltage divider |
| Left servo orange | B24 | Signal |
| Left servo brown | C18 | GND |
| Left servo red | B26 | Power |
| Right servo orange | B25 | Signal |
| Right servo brown | D18 | GND |
| Right servo red | C26 | Power |
| Ground jumper | B17 to A18 | Common ground |
| Power jumper | C14 to A26 | 5V |

## 3D-Printed Enclosure

We designed and modeled our own enclosure to house the electronics while allowing the ultrasonic sensor to function as the fly's eyes and the servo motors to move its wings: 
- [Bottom enclosure](<Fly Enclosure - Bottom Part.stl>)
- [Top enclosure](<Fly Enclosure - Top Part.stl>)
- Wings
  - [Left](<Wings - Left Side.stl>)
  - [Right](<Wings - Right Side.stl>)
- [Stress Level Monitor enclosure bottom (2nd ESP)](<Stress Level Holder - 2nd ESP Enclosure.stl>)
- [Stress Level Monitor enclosure top (2nd ESP)](<Stress Level Holder - 2nd ESP Lid.stl>)

![RoboFly Enclosure](enclosure-preview.gif)

## DIY Wings

We created paper wings to better emulated the delicate and fluttery nature of fly wings. To make them, 
1. Fold a piece of paper twice to create a smaller rectangle.
2. Sketch a fly wing (about 1.5-2 inches long) and cut it out, creating four at a time. Two pieces will make one wing (one is the front and one is the back of a wing)
   ![Reference Images](fly_section_reference.png)
3. Draw in fly wing sections and color them according to your preference.
4. Glue the fly wings together but leave the inner section separate. This will attach to our servo horn later. 
   ![Reference Images](fly_wing_final.png)
5. Done!

### Assembly Instructions

1. Download and 3D print both enclosure pieces.
2. Assemble the circuit according to the Fritzing diagram.
3. Position the ultrasonic sensor so that its two transducers face outward inside the enclosure.
6. Mount the servo motors on either side of the enclosure.
7. Attach lightweight wings to the servo horns.
8. Secure the electronics and attach the top enclosure piece.

## Software Setup

### Required Software and Libraries

- Arduino IDE
- ESP32 board package by Espressif Systems
- ESP32Servo
- TFT_eSPI
- ESP-NOW

### Installation

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Install the **esp32 by Espressif Systems** board package through the Boards Manager.
3. Install the following libraries:
   - **ESP32Servo** — Fly controller
   - **TFT_eSPI** — Dashboard
4. Configure `TFT_eSPI` for the LilyGO T-Display
5. Place each Arduino sketch in a folder with the same name:
   - `fly_board/fly_board.ino`
   - `fly_dashboard/fly_dashboard.ino`
6. Place an identical copy of `fly_message.h` in both sketch folders.
7. Wire the ultrasonic sensor and servos to the fly ESP32 according to the [Wiring](#wiring) section. 
8. Connect both ESP32s to your laptop using USB cables.
9. In the Arduino IDE, select Tools → Board → ESP32 Dev Module.
10. Select the appropriate port for each ESP32 and upload the corresponding sketch:
    - **ESP32 #1 (Fly Controller)** — `fly_board.ino`
    - **ESP32 #2 (Anxiety Monitor)** — `fly_dashboard.ino`
11. Run it and have fun!
