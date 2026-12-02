# Firefly Field: Pseudocode

Follows the FigJam flow ([flow.png](flow.png)) box by box. All numbers are the real ones used in the code.

```
THE JAR (ESP32)
===============

WHEN the jar is switched on:
    read the light sensor for 3 seconds
    BRIGHT = the average reading (at least 300)        -- tested: 1186
    DARK   = 15% of BRIGHT                             -- tested: 177
    start the FireflyField WiFi (password "fireflies", address 192.168.4.1)

REPEAT forever (about every 5 ms):
    reading = the light sensor (0 = dark, 4095 = bright)
                                -- tested: 1150-1500 outside, 1-50 covered by a hand
    IF reading is brighter than BRIGHT:
        BRIGHT = reading, DARK = 15% of the new BRIGHT
    light level = where reading sits between DARK (0) and BRIGHT (100)
    LED target  = the opposite of light level (darker room = brighter LED)
                  full brightness once light level is 50 or less
    move the LED 5% of the way toward its target   -- so it fades smoothly
    red at full, green at 80%                      -- bright enough to shine through the frost
    every 200 ms: send "reading,light level" over USB
    answer the page if it asks for the light or the cricket song

WHEN the page asks for the cricket song:
    REPEAT 3 times:                       -- 3 trills
        REPEAT 4 times:                   -- 4 clicks = one "tr-r-r-rt"
            buzzer on for 15 ms, off for 25 ms
        wait 300 ms


THE PAGE
========

WHEN the page opens:
    show the day scene, the test slider and the "Connect sensor" button

IF the visitor is using the USB cable:
    IF the browser is not Chrome or Edge:
        show ERROR "Browser can't use USB" → go back to choosing USB or WiFi
    visitor presses "Connect sensor"
    IF no board was chosen in the popup:
        show ERROR "No board chosen" → go back to "Connect sensor"
    IF the port won't open:
        show ERROR "Port busy, close Serial Monitor" → go back to "Connect sensor"
OTHERWISE:
    visitor joins FireflyField WiFi and opens 192.168.4.1
    IF the jar doesn't answer within 1.5 seconds:
        show ERROR "Can't reach the jar" → go back to "joins WiFi"
show "Connected!" (fades away after 4 seconds) and hide the slider

REPEAT 5 times a second (every 200 ms):
    ask the jar for the light level

    IF no reading arrived:
        IF using WiFi:
            show ERROR "Lost the jar's WiFi" → go back to "joins WiFi"
        OTHERWISE IF the cable was unplugged:
            show ERROR "Cable unplugged" → go back to "Connect sensor"
        OTHERWISE IF nothing has arrived for 5 seconds:
            show ERROR "No readings, press EN"
        show the slider again so the page still works

    target = light level (0-100)

REPEAT every screen frame (about 60 times a second):
    move the scene 3% of the way toward target    -- fades like a sunset
    night picture opacity = how dark it is
    IF it is more than 30% dark: stars fade in and twinkle
    fireflies drift and glow brighter the darker it is

    IF the scene is at 10% light or less AND it isn't already night:
        it's night now
        fireflies flash
        tell the jar to play the cricket song
    IF the scene goes back above 30% light:
        it's day again (night can happen again next time)
```
