# Night-Vision-Headset
Head-mounted NIR camera for low-light navigation.

## Hardware
- ESP32-CAM (AI Thinker) with OV2640 (IR filter removed)
- GC9A01 round display, 240x240
- 4x AA battery holder
- DC buck converter, set to 5 V
- 850nm IR flashlight
- 850nm IR LED ring (planned upgrade)

## Wiring
See [docs/schematic.png](docs/schematic.png).

| Display | ESP32-CAM | Note |
|---------|-----------|------|
| VCC | 3.3V | |
| GND | GND | |
| DIN | IO13 | |
| CLK | IO14 | |
| CS  | IO15 | |
| DC  | IO4, better IO2 | IO4 also drives the white flash LED |
| RST | IO16 | shared with PSRAM, so PSRAM is disabled |

**Recommended:** move DC from IO4 to IO2 and build `esp32cam_dc2`. On IO4 the
bright white flash LED lights up while the display is running.

## Software
Built with [PlatformIO](https://platformio.org/) (VS Code). The display library
and its pins are configured in `platformio.ini`, nothing else needs editing.

```
pio run -e esp32cam -t upload       # wiring as in the schematic
pio run -e esp32cam_dc2 -t upload   # DC moved to IO2
pio device monitor                  # shows FPS and errors
```

To flash with a USB-serial adapter, connect IO0 to GND and press reset.
Remove the connection and reset again to start the firmware.

- 240x240 grayscale video, fills the whole display
- Automatic contrast for dark scenes
- Two frame buffers, always showing the latest frame
- Shows an error code and restarts if the camera fails

Rotation, mirroring, brightness and contrast are set in
[include/config.h](include/config.h).

## Troubleshooting
| Problem | Try |
|---------|-----|
| Red screen with error code | Reseat the camera ribbon cable, check the 5 V supply |
| Random restarts | Weak batteries or converter, measure 5 V under load |
| Display stays black | Check the wiring and that the chosen build matches DC |
| Image upside down or mirrored | Change the settings in `include/config.h` |
| Too dark | Raise `MAX_GAIN` or set `LONG_EXPOSURE` to `true` |

## Safety
850nm light is almost invisible but can still harm your eyes, and there is no
blink reflex. Never look into the IR light or point it at people or animals.
The headset limits your field of view: do not use it in traffic.

## Current Status
Basic prototype working. Video quality limited by sensor optics and illumination.
Improvised headset, 3D printed one is planned.
Also changing the microchip to a Raspberry Pi Zero for better video quality.

## Next Steps
- Upgrade to IR-corrected lens
- Integration of MLX90640 thermal sensor

## Author
[hampterl](https://github.com/hampterl)
Projects: [Go Multitool](https://github.com/hampterl/PutPut)
