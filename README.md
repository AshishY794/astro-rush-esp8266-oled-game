# Astro Rush: a tiny space shooter on ESP8266 and a 0.96" OLED

A game console smaller than my thumb. An ESP-12E (NodeMCU), a 0.96 inch SSD1306 OLED and 3 buttons. You fly a ship, dodge rocks and shoot them. My best score is 68. Can you beat it?

- Watch it: https://youtube.com/shorts/C1g59fr2NDU
- Full build guide: https://www.oledanimationmaker.com/blog/astro-rush-esp8266-oled-space-shooter-game.html
- Free OLED tools: https://www.oledanimationmaker.com

![Astro Rush wiring diagram](circuit_diagram.png)

## Parts

- 1 x ESP-12E NodeMCU board (ESP8266)
- 1 x 0.96 inch OLED display, SSD1306, I2C (4 pins)
- 3 x push buttons
- Jumper wires, breadboard or PCB, USB cable
- Optional: 1 passive buzzer

## Wiring

| From | To |
|---|---|
| OLED VCC | 3V3 |
| OLED GND | GND |
| OLED SCL | D1 |
| OLED SDA | D2 |
| UP button | D5 and GND |
| DOWN button | D6 and GND |
| FIRE button | D7 and GND |
| Buzzer + (optional) | D8, buzzer - to GND |

No resistors needed. The code uses the internal pull-ups.

## How to upload

1. Install the Arduino IDE.
2. File > Preferences > Additional boards manager URLs, add `http://arduino.esp8266.com/stable/package_esp8266com_index.json`
3. Tools > Board > Boards Manager: install "esp8266".
4. Library Manager: install "Adafruit SSD1306" and "Adafruit GFX Library".
5. Open `AstroRush/AstroRush.ino` (keep it inside the AstroRush folder).
6. Tools > Board: "NodeMCU 1.0 (ESP-12E Module)", then pick your port.
7. Press Upload.

## How to play

- Press any button to start.
- UP and DOWN move the ship.
- The ship shoots by itself. Hold FIRE to shoot faster.
- Every 10 hits the game gets faster. You have 3 lives.
- Your high score is saved on the board.

## Screen stays black?

- SCL goes to D1 and SDA to D2. Swapping them is the usual mistake (the code also tries the swapped way).
- VCC on 3V3, GND on GND, and push the wires in firmly.
- Loose breadboard wires are the most common cause. A PCB fixes this.

## More from OLED Animator

- Website: https://www.oledanimationmaker.com
- Instagram: https://www.instagram.com/oled_animator
- YouTube: https://www.youtube.com/@oled_animator
- Threads: https://www.threads.net/@oled_animator
- Facebook: https://www.facebook.com/profile.php?id=61592347571337

Built one? Tag @oled_animator, I'd love to see it.
