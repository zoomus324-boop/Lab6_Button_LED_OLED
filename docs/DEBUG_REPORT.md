Lab 6: Hardware & Software Debugging Report
Project: Lab6_Button_LED_OLED

Microcontroller: STM32F411CEU6 (Black Pill)

Environment: Ubuntu Linux, STM32CubeIDE 2.3.0 (STM32 HAL), Minicom

Part 1: Hardware Setup & Debugging
1.1 Circuit Overview
The circuit was built on an 830-point breadboard around the STM32F411CEU6 board. All components share a common ground (GND) connected from pin G on the STM32 to the bottom blue power rail (-).
Push Button (PB1): Configured as an active-low input using the MCU's internal pull-up resistor (GPIO_PULLUP). When released, PB1 reads HIGH (3.3V); when pressed, it connects directly to GND and reads LOW (0V).
LED (PB0): Configured as a push-pull output connected in series with a 220 Ω current-limiting resistor to GND.
OLED Display (PB6, PB7): Communicates over I2C1 (SCL on PB6, SDA on PB7) powered by 3.3V.
UART Interface (PA9, PA10): Connected to a CP2102 USB-to-UART adapter (TXD to PA10, RXD to PA9, plus shared GND) for serial monitoring.
1.2 Hardware Issues & Fixes
Missing Common Ground and Split Breadboard Power Rails
What happened: At first, none of the external components worked properly. Checking the wiring showed that the ground jumper from the STM32 was accidentally plugged into the column next to PC14 (column 4) instead of pin G (column 19), leaving the entire blue rail floating. After moving the wire to pin G, the OLED on the left side turned on, but the LED and button on the right side still did not respond.
How it was fixed: Inspecting the 830-point breadboard revealed that the long side power rails are split in the middle (around columns 30–35). Adding a short jumper wire to bridge the left and right halves of the blue (-) rail restored ground continuity across the entire board.
LED Short-Circuited on the Same Breadboard Column
What happened: Even when PB0 output HIGH, the external LED stayed off. Both the anode (+) and cathode (-) of the LED had been plugged into the same vertical 5-hole column (column 39). Because holes in the same column are connected underneath, the LED was bypassed, and current flowed through the 220 Ω resistor straight to GND.
How it was fixed: Moved the LED's short leg (-) to the adjacent column (column 40) and moved its GND jumper to column 40 so current flowed properly through the resistor and LED in series.
Garbled UART Text and Intermittent I2C Failures
What happened: In Minicom, spaces in the startup message OLED detected at 0x3C occasionally turned into @ or ` (e.g., OLED@detected@at0x3C), and the MCU sometimes reported OLED not detectedbecause I2C transactions failed to receive anACK. In ASCII, space is 0x20while@is0x40and `` `` is 0x60—a likely explanation is that a loose GND wire between the CP2102 and STM32 caused the reference voltage to drift, corrupting the UART framing and interrupting I2C communication.
How it was fixed: Unplugged and firmly re-seated all jumper wires on the power rails, CP2102 adapter, and OLED pins. After tightening the connections, serial logs printed cleanly and the OLED responded reliably.
4-Pin Push Button Wiring and Pin Depth
What happened: Even after the OLED displayed the UI properly, pressing the button did nothing—yet touching the PB1 jumper wire directly to the GND rail turned the LED on immediately. Checking the switch showed that a 4-pin tactile button actually only has 2 independent poles (the two pins on the same side of the center groove are shorted together internally). In addition, the button's short metal legs were slightly lifted because the plastic housing of the jumper wires pressed against the side of the switch.
How it was fixed: Placed the button across the center gap of the breadboard, pressed it firmly down into the holes, and wired two diagonal pins (top-left to PB1, bottom-right to GND). After this change, the button responded reliably on every press.
Part 2: Software & Firmware Debugging
2.1 IDE Recovery & Configuration Check
STM32CubeIDE Crash & .ioc Editor Issue: Right after generating code with STM32CubeMX, STM32CubeIDE crashed unexpectedly. After restarting the IDE and reopening the workspace, all generated files were still intact, though double-clicking Lab6_Button_LED_OLED.ioc would not open the graphical Pinout & Configuration editor. Instead of recreating the project, I opened the .ioc file as plain text and compared it with the generated functions in main.c (MX_GPIO_Init, MX_I2C1_Init, MX_USART1_UART_Init, and SystemClock_Config). All inspected settings (PB0 Output, PB1 Input Pull-up, PB6/PB7 I2C1, PA9/PA10 USART1, and the 16 MHz HSI clock) matched and showed no conflicts among the checked configurations.
Serial Port Lock & ST-Link Utility: Running Minicom initially gave Device /dev/ttyUSB0 is locked. After the temporary lock cleared, re-running minicom -D /dev/ttyUSB0 -b 115200 opened the serial console normally. Separately, opening STLinkUpgrade 3.18.12 showed Current Firmware: Unknown because the adapter was not in DFU mode; since flashing and debugging worked without issues, no firmware update was performed.
2.2 OLED Driver Integration & I2C Verification
Driver File Structure: To keep main.c easy to read, the OLED driver was split into ssd1306.h (screen resolution 128 × 64, I2C address macros, and function prototypes) and ssd1306.c (a 128 × 64 / 8 = 1024-byte RAM framebuffer, Font5x7 character table, and HAL_I2C_Mem_Write() transfer functions).
Initialization & I2C Check: Early test code was moved inside the protected /* USER CODE BEGIN 2 */ block so regenerating code in CubeMX would not erase it. The SSD1306 uses the 7-bit I2C address 0x3C, which STM32 HAL expects shifted left by 1 bit (0x3C << 1 = 0x78). Before initializing the screen, HAL_I2C_IsDeviceReady() was called to verify that the OLED acknowledged this address, printing OLED detected at 0x3C over USART1. The project compiled with 0 errors, 0 warnings.
2.3 Runtime Bugs & Code Improvements
CPU Paused at HAL_Init() in Debug Mode:
After flashing the firmware (Download verified successfully), the OLED stayed blank. Looking at the Debug view showed that STM32CubeIDE automatically paused the CPU at a default breakpoint on HAL_Init(). Pressing F8 (Resume) immediately started the program. To run the board without a debugger attached, I terminated the debug session, flashed the binary using Run mode directly into Flash (0x08000000), and pressed the onboard NRST button to confirm it boots and runs on its own.
Non-Blocking Debouncing & State-Change-Based Updates:
To stop mechanical switch bounce from causing double triggers and prevent UART log spam while holding the button, the polling loop in while (1) was updated to use HAL_GetTick() with a 30 ms stability check (DEBOUNCE_DELAY_MS = 30U). LED toggling (PB0), OLED redrawing, and USART1 logging were grouped into System_UpdateOutputs(), which only runs when the stable button state actually changes (current_reading != stable_state). An unused duplicate while (1) block at the end of main() was also deleted.
Missing Colon (:) Character in Font5x7:
During initial display tests, strings like "BUTTON: PRESSED" showed a blank space instead of a colon because Font5x7 only included A–Z and 0–9. Adding the colon bitmap {0x00, 0x36, 0x36, 0x00, 0x00} at index 36 and handling ch == ':' in SSD1306_WriteChar() fixed the text rendering.
2.4 Final Verification Summary
Test Item
Verified Result
Pinout & Clock Settings (PB0, PB1, I2C1, USART1, HSI 16MHz)
Checked in .ioc and main.c
Project Build (main.c, ssd1306.c, ssd1306.h)
Passed (0 errors, 0 warnings)
OLED I2C Detection & Display (0x3C / 0x78)
Working (STM32 LAB 06 + live status)
30 ms Debouncing & Single-Message UART Output
Working (no bounce or hold-spam)
Standalone Boot from Flash
Verified via NRST reset after exiting Debug mode


