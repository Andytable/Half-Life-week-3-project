<img width="1922" height="1102" alt="image" src="https://github.com/user-attachments/assets/335c3ee1-51a3-4296-a9e1-e4ea5c3e9ff9" />

<img width="1470" height="956" alt="Screenshot 2026-10-21 at 11 24 57 PM" src="https://github.com/user-attachments/assets/40db9339-c648-4d63-8739-6bc9dc7d79d3" />
<img width="1938" height="1022" alt="image" src="https://github.com/user-attachments/assets/3575ff1c-61b9-4d1b-8a4b-9567902bceaf" />
<img width="1543" height="922" alt="Circuit Schematic" src="https://github.com/user-attachments/assets/ecd31d3a-9081-48d9-81a1-67aae5c3fe80" />

*Figure 1. Complete circuit schematic of the project.*

This is a simple keyboard based on the ESP32-S3. It is simply a keyboard. And a keyboard is used to play music notes. And this. Is the keyboard that can be used to play music notes. And as in keyboard I meant. The MIDI keyboard. Instead of a grand piano. It has seven keys for playing the notes of the scale and three additional keys for adjusting the octave. The left key lowers the octave, the right key increases the octave, and the middle key resets 
it back to the original octave. It also has a joystick and an OLED screen for implementing automatic background chords. The joystick allows the player to change the background chord while playing, and the OLED screen displays the chord that is 
currently playing. Finally, an LED is included as a quality-of-life feature to display the current beat and indicate which functions are active. This allows the player to control the octave, background chords, and beat while keeping the keyboard 
simple and easy to use.


Schematics and PCB

For my schematics, I started with a Fritzing project because I felt more comfortable seeing everything on a breadboard, but it turned out to be a mess. I made a draft in Fritzing and originally planned to use an STM32, but I dropped that idea because I’m more familiar with the ESP32. After I fixed the Fritzing draft, I went back to KiCad to work on the schematic.
I wasn’t planning to make a PCB at first, but my friend pointed out that a breadboard build would be easy to take apart and might not get approved as a hardware project. So I decided to make a schematic for the PCB, and to my surprise, it was much easier to work with. Since there were a lot of switches and buttons, I separated them into groups so I wouldn’t mix them up. I grouped seven buttons together for the keys and kept the other three separate because they control the chords and beats.
The PCB layout changed multiple times. I moved the ESP32 to the top-right corner after getting feedback on my first-week project that nearby electronics could affect its wireless signal. I don’t expect that to be a big issue here because this project doesn’t use Wi-Fi, but I’ll keep it in mind for my next project.
 I decided to make my joystick on the top left because well while my right hand is playing the it will be pretty uncomfortable have the joystick also in the middle on the right in that case sometimes I have to stretch long wires across the board to reach the joystick which does look pretty ugly but I have no other choices. 
 <img width="1457" height="910" alt="image" src="https://github.com/user-attachments/assets/5774a7b8-825d-4e9f-931c-1c98137a4586" />

## Bill of Materials (BOM)

| Product | Qty | Price (USD) | Vendor |
| :--- | :---: | ---: | :--- |
| ESP32-S3-DevKitC-1 (44-pin, N8R2) | 1 | $6.90 | [AliExpress](https://www.aliexpress.com/item/1005006737960797.html) |
| MAX98357A I2S 3W Mono Amplifier | 2 | $3.08 | [AliExpress](https://www.aliexpress.com/item/1005007003802663.html) |
| 4-Ohm 3W Speakers | 2 | $2.42 | [AliExpress](https://www.aliexpress.com/w/wholesale-3W-4-Ohm-3070-enclosed-speaker-pair.html) |
| Outemu MX Linear Red Switches (10-pack) | 7 | $3.27 | [AliExpress](https://www.aliexpress.com/w/wholesale-MX-linear-red-switches-10pcs.html) |
| 1u MX Blank PBT Keycaps (10-pack) | 7 | $3.69 | [AliExpress](https://www.aliexpress.com/w/wholesale-1u-MX-keycaps-10pcs.html) |
| 0.96" SSD1306 128×64 I2C OLED Display | 1 | $2.45 | [AliExpress](https://www.aliexpress.com/w/wholesale-0.96-inch-OLED-SSD1306-I2C-128x64.html) |
| KY-023 Dual-Axis Joystick Module w/ Switch | 1 | $1.39 | [AliExpress](https://www.aliexpress.com/w/wholesale-KY-023-joystick-module.html) |
| EC11 5-Pin Rotary Encoder w/ Switch | 1 | $2.29 | [AliExpress](https://www.aliexpress.com/w/wholesale-EC11-rotary-encoder-20mm-D-shaft.html) |
| 6×6×7 mm Tactile Push Buttons (50-pack) | 3 | $2.37 | [AliExpress](https://www.aliexpress.com/w/wholesale-6x6x7mm-tactile-push-button-switch.html) |
| 5 mm Red LEDs (100-pack) | 3 | $2.13 | [AliExpress](https://www.aliexpress.com/w/wholesale-5mm-red-LED-diode-100pcs.html) |
| 1/4W 1% Resistor Kit (3×220Ω, 1×15kΩ, 1×4.7kΩ) | 5 | $2.99 | [AliExpress](https://www.aliexpress.com/w/wholesale-1-4W-metal-film-resistor-kit-300pcs.html) |
| 2.54 mm 40-Pin Male & Female Header Kit | 1 kit | $2.08 | [AliExpress](https://www.aliexpress.com/w/wholesale-2.54mm-40-pin-female-male-header-kit.html) |
| 2.54 mm Dupont F-F Jumper Wires (40-pack) | 1 set | $1.81 | [AliExpress](https://www.aliexpress.com/w/wholesale-40pcs-female-to-female-dupont-jumper-wire.html) |
| M3 × 12 mm Socket Head Screws (Allowance) | 6 | $1.23 | [AliExpress](https://www.aliexpress.com/w/wholesale-M3x12mm-socket-head-screw-20pcs.html) |
| JZC-S3 Rev B 2-Layer PCB 174x102 mm (1/5 of $12.60 for 5) | 1 | $2.52 | [JLCPCB](https://cart.jlcpcb.com/quote) |
| **Parts Subtotal** | | **$40.62** | **AliExpress + JLCPCB** |
| Shipping Estimate (JLCPCB Global Standard Direct Line to Canada; AliExpress Free) | | $10.63 | [JLCPCB](https://cart.jlcpcb.com/quote) |
| Tax Reserve (13% HST on AliExpress items) | | $4.95 | Estimated Tax |
| **Total (Single-Unit Basis)** | | **$56.20** | **All Vendors** |

