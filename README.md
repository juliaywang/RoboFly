# RoboFly

RoboFly is an interactive robotic fly that becomes increasingly anxious as people approach it. An ultrasonic sensor acts as its eyes, two servo motors flap its wings, and a second ESP32 wirelessly displays its anxiety level. Our goal is to combine biomimicry, kinetic sculpture, and physical computing to give an inanimate object an expressive personality and humorously explore personal space.

![Rotating preview of the assembled RoboFly enclosure](docs/enclosure-preview.gif)

*CAD preview rendered from our two STL files. A GIF of the completed fly in motion will be added here.*

## How it works

- **ESP32 #1 (fly controller)** reads the HC-SR04 distance sensor, maps proximity to an anxiety level (0–100%), and controls the two SG90 wing servos. The closer someone gets, the faster the wings flap.
- **ESP32 #2 (anxiety monitor)** receives the distance and anxiety level through ESP-NOW and displays them on its built-in screen. The intended ESP-NOW link allows the boards to communicate without connecting to a Wi-Fi network.

## Materials

| Component | Quantity |
| --- | ---: |
| LilyGO TTGO T-Display ESP32 (original ESP32 model) | 2 |
| HC-SR04 ultrasonic sensor | 1 |
| SG90 micro servo with horn | 2 |
| 400-point solderless breadboard | 1 |
| 1 kΩ resistor | 1 |
| 1.5 kΩ resistor | 1 |
| Male-to-female jumper wires | 6 |
| Male-to-male jumper wires | 8 |
| USB data cables | 2 |
| Custom 3D-printed fly enclosure and lightweight wings | 1 set |

## Circuit

![RoboFly breadboard wiring diagram](docs/Robotic_Fly_preview.png)

[Editable Fritzing project](docs/Robotic_Fly.fzz)

The diagram represents the documented laptop-only prototype configuration. The sensor is positioned near the center of the breadboard, and the secondary ESP32 is powered separately by USB with no wired peripherals.

Disconnect power while wiring. The standard HC-SR04 has a 5 V ECHO output. Use the two resistors as shown to lower this signal to about 3 V before connecting it to the ESP32 input. Both servos and the sensor share the controller's ground.

| Component / lead | Breadboard hole | ESP32 #1 pin or purpose |
| --- | --- | --- |
| HC-SR04 VCC | A14 | 5 V |
| HC-SR04 TRIG | A15 | GPIO 26 |
| HC-SR04 ECHO | A16 | Voltage divider input |
| HC-SR04 GND | A17 | Ground |
| ESP32 5V | B14 | Sensor supply |
| ESP32 GPIO 26 | B15 | TRIG |
| ESP32 GPIO 27 | D20 | Divided ECHO |
| ESP32 GND | B18 | Common ground |
| ESP32 GPIO 25 | A24 | Left wing signal |
| ESP32 GPIO 33 | A25 | Right wing signal |
| 1 kΩ resistor | B16 → B20 | ECHO to divider output |
| 1.5 kΩ resistor | C20 → E18 | Divider output to GND |
| Left servo orange | B24 | Signal |
| Left servo brown | C18 | GND |
| Left servo red | B26 | Motor supply |
| Right servo orange | B25 | Signal |
| Right servo brown | D18 | GND |
| Right servo red | C26 | Motor supply |
| Ground jumper | B17 → A18 | Joins sensor and common ground |
| 5 V jumper | C14 → A26 | Prototype USB-only motor supply |

A–E holes in the same numbered row are electrically connected. F–J and side rails are unused in this layout. Confirm wire colors against the labels on your servo model.

**Power:** Two SG90s can cause substantial current spikes, especially with loaded wings. The prototype's USB-only wiring is documented above; do not assume that every ESP32 board or laptop port can safely supply the motors. For a reproducible build, use a regulated 5 V supply rated for both servos' peak current (e.g. 2 A for typical small SG90s) if the USB path's capacity is unverified. In that case remove the C14 → A26 jumper, connect the supply's positive lead to A26, and connect its negative lead to row 17 (such as C17), which is linked to the ESP32 ground. Never join the external +5 V and USB +5 V outputs.

## Fabrication

Download and 3D print both parts of our enclosure:

- [Bottom part (.stl)](models/fly-enclosure-bottom.stl)
- [Top part (.stl)](models/fly-enclosure-top.stl)

The bottom model measures approximately 110 × 80 × 42 mm, and the top part measures approximately 90 × 80 × 8 mm (assuming the STL units are millimeters). Inspect both in your slicer and make sure the electronics fit before printing.

1. Print the two enclosure pieces. Use your slicer's preview to determine whether supports are needed.
2. Assemble and test the electronics on the breadboard before putting them in the body.
3. Position the ultrasonic sensor so its two transducers face outward and can detect an approaching viewer. Secure the breadboard, ESP32 and servo motors, leaving room for the USB cable and moving parts.
4. Attach lightweight wings to the two servo horns. Center the servos before attaching the wings, and leave enough clearance for them to flap freely.
5. Fit the top enclosure piece and check that nothing obstructs the wing movement.

## Install and run

**Firmware pending:** The final Arduino sketches have not been added yet. The steps below outline the intended setup and will be checked against the final code before submission.

1. Install [Arduino IDE](https://www.arduino.cc/en/software).
2. In Boards Manager install **esp32 by Espressif Systems**. Select the board matching the original LilyGO T-Display and its USB serial port.
3. Install the libraries specified in the final sketches. For our planned implementation, these are ESP32Servo and TFT_eSPI (ESP-NOW and Wi-Fi are included with the ESP32 board package).
4. If using TFT_eSPI on the original T-Display, enable its **Setup25_TTGO_T_Display** configuration in `User_Setup_Select.h` and leave other setup includes disabled.
5. Upload the fly controller sketch to ESP32 #1 and the anxiety monitor sketch to ESP32 #2 once the files are added. Verify that the ESP-NOW settings in both sketches match.
6. Test the distance readings with the motor power disconnected. Then test the servos with the wings detached and a verified power source. Check that moving closer changes the readings and the anxiety display.
7. Attach the wings, test the assembled fly, and adjust the servo angles and flap timing as needed.


## Troubleshooting

- **Sensor always returns no echo:** Check VCC, common ground, TRIG/ECHO pin assignments, resistor values and breadboard rows.
- **ESP32 resets or servos twitch:** Verify motor power capacity and secure all ground connections. Use a separate regulated motor supply if needed.
- **Receiver shows a blank screen:** Verify the TFT_eSPI Setup25 configuration and board model.
- **Receiver shows connection lost:** Verify that both boards use the same ESP-NOW channel and packet format, as defined in the final sketches.
- **Wings move into the enclosure:** Disconnect motor power and reduce the range of motion before reattaching the wings.

## Final submission checklist

- [x] Design goals and interaction description
- [x] Parts list, wiring and Fritzing diagram
- [x] Original enclosure STL files
- [x] CAD preview GIF
- [ ] Final fly controller and anxiety monitor code
- [ ] Confirm Arduino board/library versions and upload steps against the final code
- [ ] Replace the CAD preview with a GIF of the physical fly in action

## References

- [Original LilyGO T-Display documentation](https://wiki.lilygo.cc/products/t-display-series/t-display/)
- [ESP-NOW documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/espnow.html)
- [ESP32Servo library](https://github.com/madhephaestus/ESP32Servo)
- [TFT_eSPI library](https://github.com/Bodmer/TFT_eSPI)
- [HC-SR04 wiring and voltage-level guidance](https://learn.adafruit.com/ultrasonic-sonar-distance-sensors/pinouts)
