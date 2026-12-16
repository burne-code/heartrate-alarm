# m5hrmon

Heart-rate alarm for the M5Stack Core2. It connects to a Bluetooth LE heart-rate
strap and alerts with screen, tone and vibration when the heart rate stays out of
range or the signal is lost.

## Hardware

- M5Stack Core2
- Any BLE heart-rate sensor that implements the standard Heart Rate Service
  (0x180D), e.g. most chest straps

## Building and flashing

Uses [PlatformIO](https://platformio.org/):

```sh
pio run -t upload      # build and flash
pio device monitor     # serial monitor, 115200 baud
```

## Behaviour

- Scans for the first device advertising the Heart Rate Service and connects to it.
- Green screen with the current bpm while the heart rate is within range.
- Alarm (red screen, beep, vibration) when:
  - the heart rate is below 50 or above 150 bpm for more than 5 seconds;
  - no heart-rate data has arrived for 5 seconds;
  - the connection is lost after a successful first connection.
- Limits and timings are constants at the top of `heartratemonitor.cpp`.

## Status

Done:

- [x] Connect to a standard BLE heart-rate sensor
- [x] Display current heart rate
- [x] Out-of-range alarm with debounce
- [x] Alarm on stale data and on lost connection
- [x] Automatic reconnect

To do:

- [ ] Adjustable alarm levels (low/high limits)
- [ ] Adjustable sound volume
- [ ] A pleasanter alarm sound instead of the harsh beep

## License

This work is licensed under
[Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International](https://creativecommons.org/licenses/by-nc-sa/4.0/)
(CC BY-NC-SA 4.0).
