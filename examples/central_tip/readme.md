# central_tip

## Overview
Application demonstrating very basic BLE Central role functionality by scanning for
other BLE devices and establishing a connection with the first scanned Time Server.

## Prepare the Demo
1.  Open example's project and build it.
2.  Connect a USB cable between the PC host and the OpenSDA USB port on the target board.
3.  Open a serial terminal on PC for OpenSDA serial device with these settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
4.  Download the program to the target board.
5.  Either press the reset button on your board or launch the debugger in
    your IDE to begin running the example.

## Running the demo
The demo does not require user interaction.

The application will automatically start scanning and will connect to the first
advertiser who is advertising the Current Time Service.

If the connection is successful, the application performs service discovery to find the
characteristics of the Current Time Service. If discovery is successful,
the application will subscribe to receive time notifications from the peer.

The application will display the received notifications in the console.

## Supported Boards
- [FRDM-RW612](../_boards/frdmrw612/central_tip/example_board_readme.md)
- [RD-RW612-BGA](../_boards/rdrw612bga/central_tip/example_board_readme.md)
- [FRDM-MCXN947](../_boards/frdmmcxn947/central_tip/example_board_readme.md)
- [FRDM-MCXN947T](../_boards/frdmmcxn947t/central_tip/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
