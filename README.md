# Lab 6: Button-Controlled LED with I2C OLED Display and UART Monitoring

A peripheral interfacing lab project on the **STM32F411CEU6 (Black Pill)** board using the STM32 HAL library.  
The system reads a physical push button (with switch debouncing), turns an external LED on or off accordingly, displays the current status on a 0.96-inch I2C OLED screen, and sends monitoring logs to a host PC over UART.

## 1. Objectives
* Practice combining multiple peripherals simultaneously on STM32: **GPIO Output**, **GPIO Input (Internal Pull-up)**, **I2C1**, and **USART1**.
* Understand and handle mechanical switch bounce (*debouncing*) using `HAL_GetTick()` instead of blocking the program with `HAL_Delay()`.
* Separate the peripheral driver (`ssd1306.h`, `ssd1306.c`) from `main.c` for cleaner code organization.
* Update the LED, OLED display, and UART output only when the button state actually changes (preventing repetitive log spam on the terminal while holding the button).

## 2. Components & Tools
* **Hardware:** STM32F411CEU6 (Black Pill, 16 MHz HSI clock), ST-LINK V2 programmer, CP2102 USB-to-UART converter, 830-point breadboard, 0.96" SSD1306 OLED display (I2C, address `0x3C`), 4-pin tactile push button, 5mm LED, `220 Ω` resistor, jumper wires.
* **Software:** Ubuntu Linux, STM32CubeIDE 2.3.0, STM32 HAL library, Minicom.

## 3. Pinout

| Component / Module | Component Pin | STM32F411 Pin | Connection Notes |
| :--- | :--- | :--- | :--- |
| **Power & Common Ground** | Blue rail (`-`) | `GND` (`G`) | Shared GND for STM32, OLED, CP2102; bridged across both halves of the breadboard |
| **ST-LINK V2** | `DIO` / `SCK` / `GND` / `3.3V` | `PA13` / `PA14` / `GND` / `3V3` | Firmware flashing and debugging via SWD |
| **CP2102 (UART)** | `TXD` / `RXD` / `GND` | `PA10` / `PA9` / `GND` | Cross-connected TX–RX for `USART1` (`115200 8N1`) |
| **LED + 220 Ω Resistor** | Long leg (`+`) / Short leg (`-`) | `PB0` / `GND` | `GPIO_Output` (Push-Pull), wired in series with a `220 Ω` resistor |
| **Push Button** | 2 diagonal pins | `PB1` / `GND` | `GPIO_Input` (Internal Pull-up), active-low (pulls `LOW` when pressed) |
| **SSD1306 OLED** | `VCC` / `GND` / `SCL` / `SDA` | `3V3` / `GND` / `PB6` / `PB7` | `I2C1` communication at 100 kHz |

## 4. Directory Structure & Program Flow

```text
Lab6_Button_LED_OLED/
├── Core/
│   ├── Inc/
│   │   ├── main.h          # Pin definitions and system-level declarations
│   │   └── ssd1306.h       # OLED function prototypes and I2C address macros
│   └── Src/
│       ├── main.c          # Peripheral init, button polling, debouncing, and output control
│       └── ssd1306.c       # Screen initialization, 1024-byte framebuffer, 5x7 font, and I2C transfers
├── Drivers/                # CMSIS and STM32F4xx HAL libraries
└── Lab6_Button_LED_OLED.ioc
```

**How the program works:**
1. **Startup:** Initializes GPIO, I2C1 (100 kHz), and USART1 (115200 baud). Uses `HAL_I2C_IsDeviceReady()` to check if the OLED responds at address `(0x3C << 1)`, then initializes the display and prints the initial state (`RELEASED` / `OFF`).
2. **Main Loop (`while(1)`):**
   * Continuously polls the state of pin `PB1`.
   * When the signal changes, starts timing with `HAL_GetTick()`. If the state remains stable for **30 ms**, it confirms a valid press or release.
   * If the new state differs from the previous stable state, calls `System_UpdateOutputs()` to toggle the LED on `PB0`, redraw the OLED content from the framebuffer (1024 bytes), and send a single status line over `USART1`.

## 5. How to Build and Run

1. Open **STM32CubeIDE**, go to **File → Open Projects from File System...**, and import the `Lab6_Button_LED_OLED` folder.
2. Press `Ctrl + B` to build the project and verify the Console reports `0 errors, 0 warnings`.
3. Connect the ST-LINK V2 to your PC and press `Ctrl + F11` (**Run**) to flash the firmware directly into Flash memory for standalone execution (if running in Debug mode and the CPU halts at a breakpoint on `HAL_Init()`, press `F8` to resume).
4. Connect the CP2102 adapter and open a serial terminal with Minicom to monitor UART logs (`115200 baud, 8N1`):
   ```bash
   minicom -D /dev/ttyUSB0 -b 115200
   ```
   *(Note: The port name `/dev/ttyUSB0` may vary depending on your system, e.g., `/dev/ttyUSB1`; check available ports with `ls /dev/ttyUSB*`).*

## 6. Observed Results

| Action | LED (`PB0`) | OLED Display (`128×64`) | Minicom Log |
| :--- | :--- | :--- | :--- |
| **Power-up / Button Released** | Off (`OFF`) | `STM32 LAB 06`<br>`BUTTON: RELEASED`<br>`LED:    OFF` | `OLED detected at 0x3C`<br><code>Button RELEASED &#124; LED OFF</code> |
| **Button Pressed & Held** | On (`ON`) | `STM32 LAB 06`<br>`BUTTON: PRESSED`<br>`LED:    ON` | <code>Button PRESSED &#124; LED ON</code> |
| **Button Released** | Off (`OFF`) | `STM32 LAB 06`<br>`BUTTON: RELEASED`<br>`LED:    OFF` | <code>Button RELEASED &#124; LED OFF</code> |

## 7. Practical Notes from Hardware Assembly
* **Split power rails on the 830-point breadboard:** A jumper wire must bridge the left and right halves of the blue (`-`) rail; otherwise, components placed on the right half will lose their ground connection.
* **4-pin tactile push button:** Internally, it only has 2 independent poles (the two pins on the same side of the center groove are shorted together). Wire **two diagonal pins** across the center groove and press the button firmly into the breadboard for solid contact.
* **Standalone execution:** Once the firmware is flashed and the MCU is no longer held halted by the debugger, the board runs independently. Press the onboard `NRST` button to reset the MCU and verify standalone boot.
