# Pinch-to-fist bench demo
This is a separate PlatformIO project. The ESP32 is the BLE mouse host; no
UDP, Python, credentials or computer are in the runtime path. Motor hooks
print to serial until Electrical supplies the actual routines.

1. Select mouse mode on the band and map pinch to the primary mouse button.
   On a computer try dragging an item while holding the pinch. If it only
   clicks, the ESP32 cannot infer when your fingers physically separate.
   Disconnect the computer/phone from the band and make the band discoverable.
2. From this directory run the commands below. Use esp32dev for a classic
   ESP32 Dev Module or esp32c6 for a C6 DevKitC-1. Confirm the board marking.
   If needed add --upload-port PORT to the upload command.
   
       pio run -e esp32dev
       pio run -e esp32dev -t upload
       pio device monitor -b 115200

3. Scanner prints advertised names. Set BAND_NAME at the top of src/main.cpp
   to the exact name you see, rebuild and upload. Pair only the intended
   device in the test area. A BLE mouse can stand in if the band is absent.
4. With motor power off, wait for "Mouse ready". Press/pinch, hold, move,
   release: expect one CLOSE, no repeats while held, then one OPEN. Disconnect:
   expect STOP and a new scan. Repeat after reconnect. A missing report does
   not mean release. If holding a pinch prints both lines immediately, use a
   supported hold/drag mapping or agree on a click-toggle demo before enabling motors.
5. Electrical: initialize the known motor driver in setup and connect closeFist,
   openHand and stopDrive to calibrated, nonblocking pose requests and drive
   disable. Service any required motion controller periodically. Enforce travel
   and drive-time limits on the board; holding a pose must not mean continuously
   driving a stalled motor. Flash only after confirming pin mapping and start
   with the hand unworn. The three hooks here are serial-only.
6. If subscription fails, verify mouse HID output is enabled, disconnect
   competing hosts and retry pairing. The firmware handles common HID report
   maps and standard boot mouse mode; a proprietary-only stream won't work.
   Keep the laptop-to-UDP route available for the Sunday demo.

Host parser check (from this directory):
    c++ -std=c++11 tests/button_test.cpp -o /tmp/button_test && /tmp/button_test
