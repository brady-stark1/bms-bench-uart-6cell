# Six-cell UART bench voltage monitor

Members: Aagam Jain, Brady Stark

1. Connect the ST-LINK programmer to the board’s SWD interface and USB to your computer.
2. Import the repository into STM32CubeIDE. 
3. cd the file you downloaded the github to inside the terminal
4. copy and paste this in the terminal

python3 -m pip install -r laptop/requirements.txt
python3 laptop/run.py --list-ports
python3 laptop/run.py --mode serial --port PORT NUMBER

5. Open http://127.0.0.1:8765 in your browser for cell voltage readings

The external libraries that were used were 
1. STM32CubeF4 HAL: configures and operates the STM32’s GPIO, SPI, UART, clocks, and timers.
2. ARM CMSIS: provides Cortex-M4 and STM32F405 device definitions.
3. Newlib-nano: supplies C standard-library functions such as snprintf and memcpy; bundled with the Arm GNU toolchain.
4. pySerial 3.5: lets the Python application receive UART data through the USB serial adapter.

