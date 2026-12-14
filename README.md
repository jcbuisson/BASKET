# BASKET

[BASKET.ino](BASKET.ino) turns an ESP32 and a DFPlayer Mini into a sound player triggered by movement, a push button, or a serial command. The ESP32 handles the inputs and selects tracks. The DFPlayer reads MP3 files from its own microSD card and drives the speaker.

**On startup, the sketch requests track 1 at volume 30 (maximum).** For a quieter first test, lower `player.volume(30)` before uploading. Each trigger requests the next track in the same sequence, wrapping from 5 to 1. Playback stops at the end of a track unless you trigger another one. A new request can interrupt a track already playing.

## Assembly and power

The BASKET circuit is soldered onto a PCB from a kit. A pack of **three AAA batteries** feeds an [adjustable DC–DC boost converter (Amazon France, ASIN B0H1R77JC6)](https://www.amazon.fr/dp/B0H1R77JC6?th=1) that powers the assembly.

The product title lists a **2–24 V DC input**, a **5–28 V DC adjustable output** and overload protection. The converter’s output setting and the exact PCB power connections are unconfirmed.

The wiring table specifies 5 V at the DFPlayer VCC pin. If the converter feeds that pin directly, verify its output is set to 5 V with a multimeter before connecting the PCB.

## Parts and wiring

Use an ESP32 development board with UART2 and GPIOs 16, 17, 26 and 27 available. Check the pinout of your specific board. You'll also need a USB data cable, a DFPlayer Mini, a microSD card, a suitable speaker, a PCB kit, three AAA batteries and a matching holder, the boost converter described above, hookup wire, one series resistor (likely 1 kΩ), a normally open momentary button and a bare two-terminal SW-520D tilt switch. You can leave both switches disconnected for a serial-only test.

Disconnect power before wiring. The numbers below are ESP32 GPIO numbers.

| Component | Connect to |
| --- | --- |
| DFPlayer VCC | 5 V supply |
| DFPlayer GND | Supply ground and ESP32 GND |
| DFPlayer TX | ESP32 GPIO16 (UART2 RX) |
| DFPlayer RX | ESP32 GPIO17 (UART2 TX) through the series resistor (likely 1 kΩ) |
| Speaker leads | DFPlayer SPK1 and SPK2, one lead each |
| Push button | Between GPIO27 and GND |
| Bare SW-520D | Between GPIO26 and GND |

Both switches use the ESP32's internal pull-ups. The button reads LOW when pressed. The SW-520D can rest open or closed. A change in either direction can trigger playback.

See the [DFRobot module pinout and specifications](https://wiki.dfrobot.com/dfr0299/) for the speaker connections and card limits. DFRobot specifies a speaker under 3 W for direct connection.

## Pinouts

Both diagrams label the same resistor `[R]`. Its estimated value is **1 kΩ**. Check the resistor markings to confirm. It sits in series between ESP32 GPIO17 and DFPlayer RX (pin 2). DFPlayer TX (pin 3) connects directly to GPIO16.

### ESP32 DevKitC V4 with a WROOM module (38 pins)

This is a reference layout because the sketch does not specify a board model. View the component side with the antenna at the top and USB at the bottom. On other boards, especially 30-pin versions, follow the GPIO labels. Check that GPIO16 and GPIO17 are available before wiring. WROVER modules reserve both for internal use.

```text
                  J2   ┌─── Antenna ───┐   J3
                 3V3   │               │   GND
                  EN   │               │   IO23
             VP (36)   │               │   IO22
             VN (39)   │               │   TX (1)
                IO34   │               │   RX (3)
                IO35   │               │   IO21
                IO32   │               │   GND ── Common ground
                IO33   │               │   IO19
                IO25   │               │   IO18
     SW-520D ── IO26   │               │   IO5
      Button ── IO27   │               │   IO17 (TX2) ──[R]──► DFPlayer RX
                IO14   │               │   IO16 (RX2) ◄── DFPlayer TX
                IO12   │               │   IO4
    Switches ── GND    │               │   IO0
                IO13   │               │   IO2
                  D2   │               │   IO15
                  D3   │               │   D1
                 CMD   │               │   D0
                  5V   └───── USB ─────┘   CLK
```

The TX and RX pins near the antenna serve the USB serial console. Use IO17 and IO16 for the DFPlayer. See [Espressif's DevKitC V4 header tables](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#header-blocks).

### DFPlayer Mini (DFR0299, 16 pins)

Look at the metal microSD holder with the card opening facing down. Pin 1 is at the upper left. Numbers here identify physical module pins.

```text
                      ┌─────────────────┐
         5 V ── 1 VCC │                 │ BUSY   16
IO17 ─[R]─────► 2 RX  │                 │ USB−   15
 ESP32 IO16 ◄── 3 TX  │                 │ USB+   14
              4 DAC_R │                 │ ADKEY2 13
              5 DAC_L │                 │ ADKEY1 12
     Speaker ── 6 SPK1│                 │ IO2    11
  Common GND ── 7 GND │                 │ GND    10
     Speaker ── 8 SPK2│                 │ IO1     9
                      └─ microSD slot ──┘
```

Connect one speaker lead to pin 6 and the other to pin 8. Leave the right-hand header and DAC outputs unconnected for this build. The sketch receives playback events over UART, so it leaves BUSY unused. See the [DFRobot pin map](https://wiki.dfrobot.com/dfr0299/#pinout).

## Prepare the microSD card

Use a FAT16 or FAT32 card up to 32 GB. Supply your own audio files. Create an `mp3` directory at the root of the card and use these exact names.

```text
/
└── mp3/
    ├── 0001.mp3
    ├── 0002.mp3
    ├── 0003.mp3
    ├── 0004.mp3
    └── 0005.mp3
```

Eject the card from your computer and insert it into the unpowered DFPlayer. The sketch uses numbered requests through `playMp3Folder()`. It queries the card's total file count up to three times for diagnostics. The configured `trackCount` always determines the cycle length.

## Build and upload

In Arduino IDE, install **esp32 by Espressif Systems** through Boards Manager and **DFRobotDFPlayerMini** through Library Manager. Open [BASKET.ino](BASKET.ino), select your board and USB port, then click **Upload**. The ESP32 core supplies `Arduino.h` and `HardwareSerial.h`.

Alternatively, use Arduino CLI from this directory. These commands assume the Espressif board index is configured and use **ESP32 Dev Module** as an example. Substitute your board identifier and the port shown by `arduino-cli board list`.

```sh
arduino-cli core install esp32:esp32
arduino-cli lib install DFRobotDFPlayerMini
arduino-cli board list
arduino-cli compile --fqbn esp32:esp32:esp32 .
PORT=/dev/cu.YOUR_PORT
arduino-cli upload --fqbn esp32:esp32:esp32 --port "$PORT" .
arduino-cli monitor --port "$PORT" --config baudrate=115200
```

## Test the controls

Open the serial monitor at **115200 baud** and reset the ESP32. The separate UART2 link to the DFPlayer runs at 9600 baud, 8 data bits, no parity and 1 stop bit. Allow several seconds for the module and card to initialize.

| Action | Expected result with no other triggers |
| --- | --- |
| Reset with a working player | Track 1 plays and the monitor prints `Ready.` followed by instructions |
| Send lowercase `p` | Track 2 plays |
| Press and release the button | Track 3 plays |
| Move the SW-520D briefly, then let it settle | Track 4 plays |
| Send `p` twice, waiting between requests | Track 5 plays, then track 1 |

Each lowercase `p` counts once. Other characters, including line endings, are ignored. The track number advances when the sketch sends a request, even if the file later fails to play. Resetting starts the sequence over.

## How input filtering works

- **Button** — The reading must remain stable for 40 ms. Only a transition to a stable LOW triggers playback. Holding the button does not repeat. Release it for at least 40 ms before pressing again.
- **SW-520D** — A GPIO interrupt counts every opening and closing and sets a pending flag. The main loop processes the flag and requests audio only when armed. Several edges can produce one request. The interrupt handler and loop protect shared data with a critical section.
- **Rearming** — After an accepted movement, the loop waits for both 150 ms without another detected change and 300 ms since the accepted movement. Continued vibration extends the wait. The button and serial command remain available during this time.

## Adjust the sketch

Edit [BASKET.ino](BASKET.ino), then rebuild and upload.

| Setting | Default | Effect |
| --- | --- | --- |
| `trackCount` | 5 | Set a positive count and provide consecutively numbered files starting at 0001. Update the hard-coded five-track startup and error messages too. |
| `player.volume(30)` | 30 | Choose 0 (mute) through 30 (maximum). |
| `DEBOUNCE_MS` | 40 | Increase if one button press registers more than once. |
| `SHOCK_QUIET_MS` | 150 | Increase if contact bounce causes repeat requests. |
| `SHOCK_MIN_INTERVAL_MS` | 300 | Increase to suppress late rebounds, or decrease for closer impacts. |
| `BUTTON_PIN`, `SHOCK_PIN` | 27, 26 | Move the switches to suitable GPIOs with internal pull-ups. |
| Last two arguments of `mp3Serial.begin()` | 16, 17 | Change UART2 RX and TX respectively. |

Some serial messages include literal GPIO numbers. Update them when changing pins. To start silently with track 1 waiting for the first trigger, remove only the `playSound();` call in `setup()`.

## Troubleshooting

Every five seconds the monitor reports cumulative raw switch changes since the interrupt was attached, the current GPIO26 level, whether the sensor is armed, and player initialization status. The raw count includes bounce. It can greatly exceed the number of sounds played.

| Symptom | What to check |
| --- | --- |
| No startup messages | Verify the USB data cable, selected port and 115200 baud setting. Reset with the monitor open. |
| `DFPlayer not found!` | Check 5 V, shared ground, crossed TX/RX and the inserted card. Reset after fixing the issue. Initialization runs once per boot. On failure the sensor interrupt stays detached and serial playback is disabled. |
| `Requested` appears but there is silence | Check the speaker across SPK1 and SPK2, volume, card format and file names. A request confirms that the sketch issued a command. Look for subsequent DFPlayer error events. |
| One track is skipped | Check that specific numbered MP3 and its extension. A missing file still consumes its place in the cycle. |
| Reported file count differs from five | Test each numbered file. The whole-card count has no effect on track selection. |
| Movement produces no sound | Wait for `Ready.` and compare raw counts before and after tilting the switch. If unchanged, check GPIO26 and GND. If counts rise but `armed=no` persists, let the switch settle. |
| One movement advances several tracks | Watch for repeated `SW-520D: shock detected.` messages. Increase the quiet time or minimum interval and repeat the test. |
