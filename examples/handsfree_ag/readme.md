# handsfree_ag

## Overview
This example demonstrates the HFP Ag basic functionality, currently support simulate an incoming call, and the call could be answered and ended.

The HFP Ag can connected at most two HFP HF devices like headphone or device running HFP HF device.
But the SCO audio can only be opened with one connection at the same time.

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
The log below shows the output of the example in the terminal window.
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
Bluetooth Handsfree AG demo start...
Bluetooth initialized
BR/EDR set connectable and discoverable done

Copyright  2024  NXP

>>
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
the bellow commands have been supported:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
"bt": BT related function
  USAGE: bt [discover|connect|disconnect|delete]
    discover             start to find BT devices
    connect              connect to the device that is found, for example: bt connect n (from 1)
    select_ag <0|1>      select the ag conn to process, <0|1> is the ag conn index
    openaudio            open audio connection without calls on the selected ag conn
    closeaudio           close audio connection without calls on the selected ag conn
    sincall              start an incoming call on the selected ag conn
    aincall [index]      accept the call on the selected ag conn. Optional [index] specifies which call to accept
    eincall [index]      end a call on the selected ag conn. Optional [index] specifies which call to end
    set_tag              set phone num tag on the selected ag conn, for example: bt set_tag 123456789
    select_codec         codec select for codec Negotiation on the selected ag conn, for example: bt select_codec 2, it will select the codec 2 as codec.
    set_mic_volume       update mic Volume on the selected ag conn, for example: bt set_mic_volume 14
    set_speaker_volume   update Speaker Volume on the selected ag conn, for example: bt set_speaker_volume 14
    stwcincall           start multiple an incoming call on the selected ag conn
    disconnect <index>   disconnect the acl connection, <index> is the acl conn's index (bt_conn_index's return value)
    delete               delete all devices. Ensure to disconnect the HCI link connection with the peer
    set_hf_ind <1|2> <enable|disable>      enable/disable the hf indicator on the selected ag conn. 1 - enhanced driver safety; 2 - battery leveldevice before attempting to delete the bonding information.
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
1) "discover" start to find BT devices, it will list all device can be found, usage
2) "connect" is used to connect to the device that is found, this demo supports connecting max 2 hf devices.
   for example: bt connect n (from 1), usage: bt connect 1
3) "select_ag" is used to select the ag connection that the other shell cmds operate.
4) "openaudio" is used to open audio connection without calls, only one connection is supported at the same time.
4) "closeaudio" is used to close audio connection without calls, only one connection is supported at the same time.
5) "sincall" is used to start an incoming call, only one connection is supported at the same time.
6) "aincall" is used to accept an incoming call. Optional [index] parameter specifies which call to accept. Only one audio connection is supported at the same time.
7) "eincall" is used to end or reject an incoming call. Optional [index] parameter specifies which call to end. Only one audio connection is supported at the same time.
8) "select_codec" is used to  codec select for codec Negotiation, for example: bt select_codec 2, it will select the codec 2 as codec, usage:
   bt select_codec 2
9) "set_mic_volume" is used to set mic volume, the value  is from 1 to 15, usage as:
    bt set_mic_volume 8
10) "set_speaker_volume" is used to set speaker volume, the value is from 1 to 15, usage as:
    bt set_speaker_volume 8
11) "stwcincall"  to start multiple an incoming call, need run "sincall" is used to start an incoming call before run the command
12) "disconnect"  to disconnect current connection
13) "delete" is used to delete all devices. Ensure to disconnect the HCI link connection with the peer device before attempting to delete the bonding information.
14) "set_hf_ind" is used to operate the hf indicator function.

Note:
1. There is a short noise can be heard at headset at the begin audio streaming when in running HFP Ag .
2. The codec power on pop noise cannot eliminate.

## Supported Boards
- [EVKB-IMXRT1050](../../_boards/evkbimxrt1050/handsfree_ag/example_board_readme.md)
- [MIMXRT1170-EVKB](../../_boards/evkbmimxrt1170/handsfree_ag/example_board_readme.md)
- [MIMXRT2660-EVK](../../_boards/mimxrt2660evk/handsfree_ag/example_board_readme.md)
- [MIMXRT1060-EVKC](../../_boards/evkcmimxrt1060/handsfree_ag/example_board_readme.md)
- [MIMXRT1040-EVK](../../_boards/evkmimxrt1040/handsfree_ag/example_board_readme.md)
- [MIMXRT1180-EVK](../../_boards/evkmimxrt1180/handsfree_ag/example_board_readme.md)
- [EVK-MIMXRT595](../../_boards/evkmimxrt595/handsfree_ag/example_board_readme.md)
- [EVK-MIMXRT685](../../_boards/evkmimxrt685/handsfree_ag/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/handsfree_ag/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/handsfree_ag/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
