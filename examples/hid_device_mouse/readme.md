# hid_device_mouse

## Overview
Application demonstrating how to act as a Bluetooth Classic HID Device (HID over BR/EDR), taking the
mouse role. The board is the HID Device side of the profile, that is the peripheral that sends input
reports; it is not a HID Host and does not consume reports from other devices.

The example registers the HID Device profile together with a complete HID SDP service record
(including the mouse report descriptor), then makes the board connectable and discoverable. Once a
HID Host (for example a Windows or Linux PC) pairs and connects, the application starts sending
mouse input reports every 100 ms, so the host cursor traces a circle on the screen.

Both HID protocol modes are supported: Report Protocol Mode (the default, buttons + X + Y + wheel
with no Report ID) and Boot Protocol Mode (Report ID 2 followed by buttons + X + Y). The Get_Report,
Set_Report, Set_Protocol, Virtual Cable Unplug, and Suspend/Resume transactions are all handled.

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

6.  Either press the reset button on your board or launch the debugger in your IDE to begin running
    the example.

## Running the demo

1.  After the board boots, the terminal shows that the device is ready and waiting for a HID Host.

2.  On the PC, open the Bluetooth settings, scan for new devices and pair with
    `edgefast_hid_device_mouse`.
    The PC recognizes it as a mouse and connects the HID channels.

3.  The cursor on the PC starts moving in a circle, which confirms that mouse input reports are
    being delivered.

The log below shows the output of the example in the terminal window.

~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
Bluetooth HID Device Mouse demo
Bluetooth initialized
HID Mouse Device ready, waiting for connections...
Connected
Security changed: xx:xx:xx:xx:xx:xx level 2 (err 0)
HID connected
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
