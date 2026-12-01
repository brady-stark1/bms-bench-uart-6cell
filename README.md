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

