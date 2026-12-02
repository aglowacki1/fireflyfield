# Firefly Field: Build Journal

## 2026-11-12: Light sensor working

- Wired the LDR as a voltage divider: 3.3V → LDR → GPIO 34 → 10kΩ → GND.
- Wrote ESP32 code that reads GPIO 34 and sends the reading over USB serial 5 times a second.
- Readings go from 0 (dark) to 4095 (bright). My room read about 3650.

## 2026-11-26: Repo, page, and artwork

- Set up the git repo and pushed it to GitHub.
- Built the first version of the web page: sky, hills and sun/moon blending from day to night, driven by a test slider.
- Painted my own day and night scenes, a firefly and a star in ibisPaint X. Re-exported day and night at the same size (2360 × 1640) so they line up exactly.
- Rebuilt the page around my artwork: the night painting fades in over the day painting, fireflies drift and glow more at night, stars fade in and twinkle.
- **Finding:** stars landed on the grass on wide screens, because the painting gets cropped to fit. Fixed by placing stars by their position on the painting instead of on the screen.
- Added the LED (fades brighter as the room gets darker) and the buzzer (chirps when it receives a "C" over serial).

## 2026-11-27: Debugging the buzzer, LDR and LED

### Buzzer
- **Finding:** the buzzer made no sound on GPIO 26. The breadboard hole for that pin looked damaged, so the pin wasn't connecting.
- **Finding:** my board is a Freenove ESP32-WROVER with a camera. GPIO 26 and 27 are wired to the camera, so I moved the buzzer to **GPIO 32**.
- **Finding:** the buzzer module was still silent because its **+ and − wires were on the wrong legs**. After swapping them it worked. It is an active, high-trigger module.
- **Finding:** "pin 32" is the ESP32's name for the pin. On my breadboard it sits in **column 14**. I was confusing breadboard numbers with pin names.

### Light sensor (LDR)
- **Problem:** the reading was stuck at 0.
- Tested each part separately:
  - Touching the GPIO 34 wire to the red rail read 4095, so the pin and the rail work.
  - Putting a jumper wire in the LDR's place read 4095, so the 10kΩ, the junction and ground all work.
  - The LDR in the same spot still read 0, even when pressing its legs. At first I thought it was broken.
  - Held the LDR in female jumper sockets instead of breadboard holes and shone a phone flashlight on it: it read 1000–2300, dropping back to 0 without the flashlight.
- **Finding:** the LDR was fine. My room at night was too dim. In dim light the LDR's resistance is so high that the voltage at GPIO 34 is too small for the ESP32 to measure, so it reads 0. My DARK/BRIGHT thresholds need to match the lighting where I present.
- **Finding:** the LDR's legs were bent so much they didn't grip the breadboard well. Female jumper sockets hold them better, which will also help when I move it into the firefly jar.

### LED
- **Problem:** the red LED stopped lighting.
- Used the GPIO 34 wire as a voltage probe:
  - The resistor's input read about 3000–3600, so GPIO 25 was on.
  - The LED's long leg read the same, so no current was flowing through the LED.
  - The LED's short leg read 0, so it was really connected to ground.
- **Finding:** the red LED was dead. I swapped in an RGB LED (common cathode: longest leg to GND) and it works.

### Uploading
- **Finding:** uploads failed with "Failed to connect to ESP32". Holding the **BOOT** button during upload fixed it. A wire had probably ended up in the EN pin's column.

## 2026-11-29: Real light readings and self-calibration

### Firefly jar
- Frosted the outside of the jar with frosting spray, in several light coats, so the LED will glow softly through it. Left the lid clear for the LDR.

### Light readings
- Took the board outside on a cloudy midday to measure real numbers:
  - Uncovered: about **1150–1500**.
  - Covered with my hand: about **1–50**.
- **Finding:** the reading depends a lot on where I am. My room at night read 0, cloudy outdoors reads about 1500, and a bright room could read 2000–3000+. Fixed DARK and BRIGHT numbers would only work in one place, and I don't know which room I'll present in.

### Self-calibration
- Changed the code so the board learns the room by itself when it powers on:
  - **BRIGHT** = the average reading over the first 3 seconds (the LDR must be uncovered).
  - **DARK** = 15% of BRIGHT.
  - BRIGHT never goes below 300, in case it powers on in a dark room.
  - If the room gets brighter later, BRIGHT goes up to match.
- Today it printed `calibrated bright=1186 dark=177`. My covered reading (1–50) is well below 177, so covering it counts as night.
- The board now sends two numbers, e.g. `1200,92`: the raw reading and a light level from 0 (night) to 100 (full room light).
- **Finding:** BRIGHT only goes up, never down, until the board restarts. If someone shines a flashlight on it, the room looks darker afterwards. Fix: unplug it or press EN with the LDR uncovered.
- **Finding:** opening the Serial Monitor restarts the board, so it re-calibrates every time.

### RGB LED wiring
- Longest leg (common, GND) in the blue rail.
- One colour leg in row 23, with the 220Ω resistor connecting it to GPIO 25.
- The other two colour legs are unused, each in its own empty row. Whichever leg is in row 23 sets the colour.

### Web page connected to the sensor
- Added a **Connect sensor** button that uses Web Serial (Chrome or Edge, over USB). When it's connected, the light level (0–100) drives the day/night fade and the test slider hides.
- **The page triggers the buzzer:** when the scene fades to night (10% light or less), the page sends "C" twice and the buzzer chirps twice. The fireflies flash brighter at the same moment. The light has to come back above 30% before it can chirp again, so it doesn't chirp over and over around the edge.
- Added error messages, each with its own fix:
  1. Browser can't use USB (Safari, Firefox, phones): use Chrome or Edge, and the slider still works.
  2. No board chosen in the port picker.
  3. Port busy: close the VS Code Serial Monitor first.
  4. Sensor unplugged: the page goes back to the slider.
  5. Connected, but no readings for 5 seconds: press EN or check the cable.
- Tested it: covering the LDR fades the scene to night, the fireflies flash, the buzzer chirps and the LED glows. Uncovering it brings the day back.

## 2026-11-30: WiFi jar and yellow firefly light

### Why WiFi
- I want the jar to work with no cable coming out of it. Over USB, the cable carried both the data and the power.
- **Data:** the ESP32 now makes its own WiFi network called **FireflyField** (password `fireflies`). It also stores the web page itself. Join the network on any phone or laptop and open **http://192.168.4.1**.
- I made it create its own network instead of joining the school WiFi, because school WiFi usually needs a login, can block devices from talking to each other, and would give the jar a different address every time. This way it works anywhere with the same name and address.
- **Power:** a USB power bank inside the jar, under a cardboard false floor.
- The page finds the jar by itself (no button). It asks for the light level 5 times a second and asks the jar to chirp when night falls.
- USB still works as a backup: plug it in, open the page with Live Server and press Connect sensor.
- New error states: "Can't reach the jar" and "Lost the jar's WiFi". The phone also says "No internet connection" on FireflyField, which is normal, because the jar isn't connected to the internet.

### Images
- **Finding:** my artwork added up to about 6.7 MB, but the ESP32 only has about 1.3 MB of space for files. I made smaller copies for the page (day and night as 1920-pixel-wide JPGs, plus a small firefly and star), about 390 KB in total. They look the same on screen. My full-size originals are kept in `art/`.

### Debugging
- **Finding:** the page stayed at night no matter how much light I shone on the sensor. The serial reading was 0 the whole time. One of the LDR's female sockets had fallen off its leg. After pushing it back on it worked. I'll tape the sockets onto the legs.

### Yellow firefly light
- In the frosted jar the red LED looked dull.
- **Finding:** taking the LED out of the jar made it much brighter, so the frost spray is blocking a lot of the light. Plan: thin the frost on the flat front panel and put the LED close behind it.
- Added the green leg on **GPIO 33**, through my second 220Ω (the jumper wire with the resistor built in), so red + green makes yellow.
- **Finding:** with both colours at full it looked green, and at 40% green it still looked green. Eyes are much more sensitive to green than red, and dimming doesn't look even to the eye. At **12% green** with full red it looks yellow.
- **Finding:** the two colours come from two separate tiny chips inside the bulb, so up close you can see them side by side. Spreading the light out (the frost, tissue over the LED, or sanding the bulb) blends them.

### Jar layout
- Bottom: power bank + breadboard + ESP32.
- Cardboard false floor, with moss and decorations on top. The LED pokes up through a hole.
- Lid: the LDR sticks up through two holes, and its wires are taped up the inside of the jar.
- Tape under the lid so the LED's glow can't reach the LDR.
- I need longer male-to-female wires for the LDR to reach the lid.

### Cricket song
- Fireflies are silent: they talk with light, not sound. What you'd hear in a firefly field at night is crickets, so I changed the buzzer from two beeps into a cricket song.
- The buzzer can't change pitch (it's an active buzzer), but it can change rhythm. One song = 3 trills, and each trill = 4 tiny clicks (15 ms on, 25 ms off) close together, which blurs into a "tr-r-r-rt". There's a 300 ms pause between trills.
- The page sends one signal at nightfall and the ESP32 plays the whole song. It plays once per nightfall, not all night, so it doesn't get annoying during a presentation.

### FigJam flow
- Made the flow in FigJam, from switching the jar on to every response, with both ways of connecting (WiFi and the USB backup).
- 7 error states, each with its own path back to where you try again: can't reach the jar, lost the jar's WiFi, browser can't use USB, no board chosen, port busy, cable unplugged, and no readings for 5 seconds.
- **Finding:** I wrote the flow as Mermaid code and imported it with a FigJam plugin (Mermaid-to-Flow). The plugin dropped every second arrow in chained lines, so I had to add the loop-back arrows by hand.
- The finished flow: [flow.png](flow.png)

### Figma screens
- Made 4 screens from real screenshots of the page, with a note under each: idle (laptop, before connecting), responding (connected and fading toward night), responding (LDR covered, full night) and error (jar unplugged, "Lost the jar's WiFi"). The three responding and error screens are at phone width, taken on my phone over the jar's WiFi.
- The screens: [screens.png](screens.png)

### Pseudocode
- Wrote the pseudocode box by box from the FigJam flow, with the real numbers from my tests and the code: [pseudocode.md](pseudocode.md).
- It's split into the jar and the page, since they're two programs running at the same time. The page has two loops: one asks for the light 5 times a second, and one animates the scene about 60 times a second so the fade looks smooth.

### Power bank and longer wires
- Ran the jar from a power bank with no laptop. It learned the room light, started the WiFi, and the page and cricket song worked from my phone.
- **Finding:** the jar is tall, so one jumper wire per LDR leg doesn't reach the lid. Chaining two male-to-female wires per leg works. Each joint is taped so it can't pull apart.
- Moved the LED onto male-to-female wires so it can sit in the moss: red leg to row 23, longest leg to the blue rail, green leg on the resistor jumper to pin 33, and the blue leg taped off.

## 2026-12-02: Making the LED brighter in the jar

### Building the jar
- Packed the power bank, breadboard and ESP32 in the bottom. The cardboard false floor tilted because all the wires are on one side, so I used foam supports taller than the wires so the cardboard rests on them and not on the wires.
- **Finding:** the power bank has no on/off button and its plug goes straight into the ESP32, so I leave it running and charge it through its charging cable.

### Brighter LED
- **Problem:** inside the frosted jar the yellow LED was still very dim, and I couldn't get the frost spray any thinner.
- **Finding:** at full darkness the code was already running red at 100%, so code can't push it past that. The real limits are the 220Ω resistors, the ESP32's 3.3V and the frost.
- Changed the code in two ways:
  1. The LED now reaches full brightness once the light level drops to 50, instead of only in pitch black. A classroom with the lights off isn't fully dark.
  2. Turned green up. Eyes see green as much brighter than red, so more green = a brighter-looking glow. 100% green looked too green, so I settled on **80%**. I care more about it being visible than about it being perfectly yellow.
- Added code for the blue leg on GPIO 13 (red + green + blue = white, the brightest), but I don't have a third resistor, so the blue leg stays taped off. Pin 13 has nothing connected, which is harmless.
- **Finding:** connecting the LED to 5V would make it about twice as bright, but it would be on all the time with no control from the sensor. The proper way is a transistor (like a 2N2222) switched by the ESP32. Never put 5V on a GPIO pin.
- Ideas if I get a resistor kit: 100Ω instead of 220Ω (about double the brightness), the blue leg, or extra LEDs sharing pins 25 and 33 with their own resistors.

## Current pins

| Part | Pin |
|---|---|
| LDR (light sensor) | GPIO 34 |
| RGB LED red leg | GPIO 25, through 220Ω |
| RGB LED green leg | GPIO 33, through 220Ω (80% brightness) |
| RGB LED blue leg | GPIO 13 in code, not wired yet (needs a resistor) |
| RGB LED longest leg | GND |
| Buzzer module (S leg) | GPIO 32 |

## Next steps
- Put the electronics into the jar and test it there (light leaks, sound through the moss, wires when opening the lid).
- Thin the frost on the front panel so the LED shines brighter.
