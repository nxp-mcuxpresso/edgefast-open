# central_ipsp

## Overview
Application demonstrating very basic BLE Central role functionality by scanning for other BLE devices and establishing a connection to the first one with a strong enough signal.

Except that this application specifically looks for IPSP Service and communicates between the devices that support IPSP is done using IPv6 packets over the Bluetooth Low Energy transport once connected.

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

5.  Either press the reset button on your board or launch the debugger in your IDE to begin running the example.

## Running the demo
The demo does not require user interaction. The application will automatically start scanning and will connect to the first advertiser who is advertising the IPSP Service. After the L2CAP credit-based channel specified by the IPSP Profile is established, the application will send a predefined test message every 5 seconds through the channel. Example output:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
Sending message...
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

## Supported Boards
- [EVKB-IMXRT1050](../_boards/evkbimxrt1050/central_ipsp/example_board_readme.md)
- [MIMXRT1170-EVKB](../_boards/evkbmimxrt1170/central_ipsp/example_board_readme.md)
- [MIMXRT2660-EVK](../_boards/mimxrt2660evk/central_ipsp/example_board_readme.md)
- [MIMXRT1060-EVKC](../_boards/evkcmimxrt1060/central_ipsp/example_board_readme.md)
- [MIMXRT1040-EVK](../_boards/evkmimxrt1040/central_ipsp/example_board_readme.md)
- [MIMXRT1180-EVK](../_boards/evkmimxrt1180/central_ipsp/example_board_readme.md)
- [EVK-MIMXRT595](../_boards/evkmimxrt595/central_ipsp/example_board_readme.md)
- [EVK-MIMXRT685](../_boards/evkmimxrt685/central_ipsp/example_board_readme.md)
- [FRDM-RW612](../_boards/frdmrw612/central_ipsp/example_board_readme.md)
- [MCX-N5XX-EVK](../_boards/mcxn5xxevk/central_ipsp/example_board_readme.md)
- [MCX-N9XX-EVK](../_boards/mcxn9xxevk/central_ipsp/example_board_readme.md)
- [MIMXRT685-AUD-EVK](../_boards/mimxrt685audevk/central_ipsp/example_board_readme.md)
- [MIMXRT700-EVK](../_boards/mimxrt700evk/central_ipsp/example_board_readme.md)
- [RD-RW612-BGA](../_boards/rdrw612bga/central_ipsp/example_board_readme.md)
- [FRDM-MCXN947](../_boards/frdmmcxn947/central_ipsp/example_board_readme.md)
- [FRDM-MCXN947T](../_boards/frdmmcxn947t/central_ipsp/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
