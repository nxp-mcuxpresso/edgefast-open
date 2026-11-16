# a2dp_sink

## Overview
Application demonstrating how to use the a2dp sink feature.

## Prepare the Demo

1.  Open example's project and build it.

2.  Connect a USB cable between the PC host and the OpenSDA USB port on the target board.

3.  Provide 5V voltage for the target board.

4.  Open a serial terminal on PC for OpenSDA serial device with these settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control

5.  Download the program to the target board.

6.  Either press the reset button on your board or launch the debugger in your IDE to begin running the example.

## Running the demo
The log below shows the output of the example in the terminal window.

~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
Bluetooth A2dp Sink demo start...
Bluetooth initialized
BR/EDR set connectable and discoverable done
Wait for connection
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Procedures to run
1. Open Android phone, and connect the "a2dp sink" device in bluetooth setting window.
2. Play music in the phone
3. The music can be heared in the audio port of the board.

## Supported Boards
- [EVKB-IMXRT1050](../../_boards/evkbimxrt1050/a2dp_sink/example_board_readme.md)
- [MIMXRT1170-EVKB](../../_boards/evkbmimxrt1170/a2dp_sink/example_board_readme.md)
- [MIMXRT1060-EVKC](../../_boards/evkcmimxrt1060/a2dp_sink/example_board_readme.md)
- [MIMXRT1040-EVK](../../_boards/evkmimxrt1040/a2dp_sink/example_board_readme.md)
- [MIMXRT1180-EVK](../../_boards/evkmimxrt1180/a2dp_sink/example_board_readme.md)
- [EVK-MIMXRT595](../../_boards/evkmimxrt595/a2dp_sink/example_board_readme.md)
- [MIMXRT2660-EVK](../../_boards/mimxrt2660evk/a2dp_sink/example_board_readme.md)
- [EVK-MIMXRT685](../../_boards/evkmimxrt685/a2dp_sink/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/a2dp_sink/example_board_readme.md)
- [MIMXRT685-AUD-EVK](../../_boards/mimxrt685audevk/a2dp_sink/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/a2dp_sink/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
