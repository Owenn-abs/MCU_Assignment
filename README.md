# CO3009 Two-Road Traffic Light

Firmware for a two-road intersection, written for the CO3009 course (semester 1, 2026-2027). It runs on an STM32F103RB (XNUCLEO-F103RB board with a Grove shield), is written in C11 and uses a 10 ms cooperative scheduler.

- **AUTO**: the lights cycle on configured timings.
- **MANUAL**: buttons switch the right of way.
- **TUNING**: buttons edit the green and amber times.
- **LCD 16x2**: shows the mode, the countdowns, and temperature and humidity from a DHT20.

## Hardware

| Device | Grove pin | STM32 pin |
|---|---|---|
| Road 1 light A / B | D4 / D3 | PB5 / PB3 |
| Road 2 light A / B | D6 / D5 | PB10 / PB4 |
| BTN1 / BTN2 (button module 1) | D7 / D8 | PA8 / PA9 |
| BTN3 / BTN4 (button module 2) | D9 / D10 | PC7 / PB6 |
| LCD1602 (PCF8574, 0x21), DHT20 (0x38) | I2C port | PB8 SCL / PB9 SDA |
| Heartbeat LEDs | on board | PA5, PC9 |

- **Light code** = (A << 1) | B: `00` off, `01` green, `10` amber, `11` red.
- **Buttons**: internal pull-up, pressed = 0.
- **Clock**: 64 MHz from HSI. TIM2 ticks every 10 ms.
- **Debug**: SWD only. JTAG is off, so PB3 and PB4 work as GPIO.

## Project structure

```
MCU_Assignment/
├── Core/
│   ├── Inc/                    headers; app_config.h holds every timing, pin, address and test flag
│   ├── Src/
│   │   ├── main.c              clock, GPIO, I2C1, TIM2 init; TIM2 interrupt calls SCH_Update()
│   │   ├── app.c               initialises the modules and registers the 13 scheduler tasks
│   │   ├── scheduler.c         array delta-list scheduler: O(1) update, one-shot tasks
│   │   ├── software_timer.c    tick-based software timers
│   │   ├── button.c            debounce, press / click / 1 s hold / auto-repeat events
│   │   ├── mode_manager.c      mode FSM: hold BTN1 1 s for AUTO -> MANUAL -> TUNING
│   │   ├── fsm_automatic.c     AUTO cycle
│   │   ├── fsm_manual.c        MANUAL road switching
│   │   ├── fsm_tuning.c        TUNING editor with save and discard
│   │   ├── global.c            shared state: mode, phases, timing config and its validation
│   │   ├── traffic_light.c     writes both roads at once, never lets both roads show green
│   │   ├── lcd.c               HD44780 driver over PCF8574, sends only changed characters
│   │   ├── lcd_ui.c            screen content for each mode
│   │   ├── dht20.c             non-blocking DHT20 driver with CRC check
│   │   ├── platform.c          hardware boundary: GPIO, I2C, critical sections
│   │   ├── diagnostics.c       heartbeat LEDs, one-shot task demo, I2C scan
│   │   ├── hw_test.c           bench tests, compiled only when a flag in app_config.h is set
│   │   └── stm32f1xx_*.c, system_*.c, sys*.c   CubeMX / CMSIS support files
│   └── Startup/                startup assembly
├── Drivers/                    STM32F1 HAL and CMSIS (HAL I2C timeouts set to 2 ms)
├── docs/                       FSM diagrams (fsm_mode, fsm_automatic, fsm_manual, fsm_tuning)
├── MCU_Assignment.ioc          CubeMX configuration
└── STM32F103RBTX_FLASH.ld      linker script
```

HAL is called only from `main.c`, `platform.c`, `hw_test.c` and the CubeMX files. The FSMs and drivers never call it.

## Build and flash

1. Install STM32CubeIDE.
2. Choose File → Import → Existing Projects into Workspace, then select this folder.
3. Run Project → Build Project. This produces `Debug/MCU_Assignment.elf`.
4. Connect the ST-LINK over SWD.
5. Choose Run → Debug As → STM32 C/C++ Application, then press Resume (F8). STM32CubeProgrammer also works: load the `.elf` and click Download.
6. Check that it runs: PA5 blinks every 0.5 s and the LCD shows the AUTO screen.

Do not regenerate code from the `.ioc`. The GPIO, I2C1 and TIM2 init code in `main.c` is written by hand outside the `USER CODE` blocks, and CubeMX would overwrite it.

## Usage

The board starts in AUTO. Hold BTN1 for 1 s to go to the next mode: AUTO → MANUAL → TUNING → AUTO. Every mode change sets both roads to red immediately. Coming back to AUTO from TUNING, both roads stay red for 1 s first.

A short press of BTN1 acts when you release it, because holding BTN1 is the mode key. The other buttons act when you press them.

**AUTO.** The cycle is road 2 green → road 2 amber → road 1 green → road 1 amber. The default is 10 s green and 3 s amber, and the amber time is shared by both roads. Red is not a separate setting: it is the other road's green plus amber (13 s).

**MANUAL.** Both roads start red.

| Button | Action |
|---|---|
| BTN1 | Road 1 green |
| BTN2 | Road 2 green |
| BTN3 | Both roads red |

A green road always goes through amber before the other road turns green. A request made during amber waits until the amber ends.

**TUNING.**

| Button | Action |
|---|---|
| BTN1 | Next field: R1 green → R1 red → R2 green → R2 red → amber |
| BTN2 | Save |
| BTN3 / BTN4 | +1 s / −1 s; holding repeats every 0.2 s |

- **Range**: values run from 1 to 99 s and wrap around.
- **Red fields**: editing a red time changes the other road's green time.
- **Blinking**: the selected light blinks. When amber is selected, both roads blink amber.
- **Save**: the two roads take turns at green for 2 s to confirm.
- **Leaving without Save**: the edit is discarded.
- **Reset**: settings are kept only in RAM, so a reset restores the defaults.

**LCD.**

| Mode | Line 1 example | Line 2 |
|---|---|---|
| AUTO | `A R1:13 G2:10` (colour and seconds left for each road) | `T:25.0C H:50.0%` |
| MANUAL | `MAN R1 G2 HOLD`, or `MAN R1 Y2:3` while amber | `T:25.0C H:50.0%` |
| TUNING | `TUNE G1 GREEN` | `10 DRAFT`, or `10 SAVED` after Save |
