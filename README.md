<img width="2367" height="1310" alt="Screenshot 2026-12-10 195431" src="https://github.com/user-attachments/assets/cce61d4b-6800-4159-bbb4-f5f842d00ee2" />
<img width="1470" height="956" alt="Screenshot 2026-10-21 at 11 24 57 PM" src="https://github.com/user-attachments/assets/40db9339-c648-4d63-8739-6bc9dc7d79d3" />
<img width="1938" height="1022" alt="image" src="https://github.com/user-attachments/assets/3575ff1c-61b9-4d1b-8a4b-9567902bceaf" />
<img width="1543" height="922" alt="Circuit Schematic" src="https://github.com/user-attachments/assets/ecd31d3a-9081-48d9-81a1-67aae5c3fe80" />

*Figure 1. Complete circuit schematic of the project.*

This is a simple keyboard based on the ESP32-S3. It has seven keys for playing the notes of the scale and three additional keys for adjusting the octave. The left key lowers the octave, the right key increases the octave, and the middle key resets 
it back to the original octave. It also has a joystick and an OLED screen for implementing automatic background chords. The joystick allows the player to change the background chord while playing, and the OLED screen displays the chord that is 
currently playing. Finally, an LED is included as a quality-of-life feature to display the current beat and indicate which functions are active. This allows the player to control the octave, background chords, and beat while keeping the keyboard 
simple and easy to use.


Schematics and PCB

For my schematics, I started with a Fritzing project because I felt more comfortable seeing everything on a breadboard, but it turned out to be a mess. I made a draft in Fritzing and originally planned to use an STM32, but I dropped that idea because I’m more familiar with the ESP32. After I fixed the Fritzing draft, I went back to KiCad to work on the schematic.
I wasn’t planning to make a PCB at first, but my friend pointed out that a breadboard build would be easy to take apart and might not get approved as a hardware project. So I decided to make a schematic for the PCB, and to my surprise, it was much easier to work with. Since there were a lot of switches and buttons, I separated them into groups so I wouldn’t mix them up. I grouped seven buttons together for the keys and kept the other three separate because they control the chords and beats.
The PCB layout changed multiple times. I moved the ESP32 to the top-right corner after getting feedback on my first-week project that nearby electronics could affect its wireless signal. I don’t expect that to be a big issue here because this project doesn’t use Wi-Fi, but I’ll keep it in mind for my next project.
 I decided to make my joystick on the top left because well while my right hand is playing the it will be pretty uncomfortable have the joystick also in the middle on the right in that case sometimes I have to stretch long wires across the board to reach the joystick which does look pretty ugly but I have no other choices. 
<img width="1588" height="900" alt="image" src="https://github.com/user-attachments/assets/b52a2a6c-6c35-4039-af91-5d73ca2eb347" />

## Bill of Materials (BOM)

| Item | Qty Needed | Buy Pack | Merchant | Price (USD) | Total (USD) | URL |
|---|---:|---|---|---:|---:|---|
| RB-Cyt-268 Joystick Module | 1 | 1 pc | RobotShop | $3.05 | $3.45 | https://ca.robotshop.com/products/robotshop-2-axis-joystick-module-button |
| Stereo Enclosed Speakers (3W, 4Ω) | 2 | 1 set of 2 | Adafruit | $7.50 | $8.48 | https://www.adafruit.com/product/1669 |
| EC11 Rotary Encoder Module | 1 | 1 module | RobotShop | $2.91 | $3.29 | https://ca.robotshop.com/products/ec11-rotary-encoder-module |
| Tactile Push Buttons (6×6mm) | 10 | 2 packs of 10 | Universal-Solder | $1.78 | $2.01 | https://www.universal-solder.ca/product/10-x-tactile-push-button-6x6-mm-short-thd/ |
| Red LED (5mm) | 3 | 50-pack | AliExpress | $1.20 | $1.36 | https://www.aliexpress.com/item/1005005510109796.html |
| Resistors (220Ω) | 3 | 100-pack | AliExpress | $1.20 | $1.36 | https://www.aliexpress.com/item/1005002369567811.html |
| OLED Display (0.96", 128×64, I2C) | 1 | 1 pc | Universal-Solder | $2.98 | $3.37 | https://www.universal-solder.ca/product/oled-i2c-0-96-inch-128x64-pixel-ssd1306-sh1106-3-5v/ |
| MAX98357 I2S 3W Class-D Amplifier | 2 | 2 modules | Universal-Solder | $5.25 | $5.93 | https://www.universal-solder.ca/product/max98357-class-d-amplifier-3w-i2s-interface/ |
| **TOTAL** | | | |  | **$29.25** | |
