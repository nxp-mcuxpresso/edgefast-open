/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __APP_HID_DEVICE_MOUSE_H__
#define __APP_HID_DEVICE_MOUSE_H__

/*******************************************************************************
 * API
 ******************************************************************************/

/*!
 * @brief Entry point of the HID Device (mouse) application task.
 *
 * Brings up the Bluetooth stack, registers the HID Device callbacks and the HID
 * SDP service record, makes the device connectable and discoverable, then feeds
 * periodic mouse input reports to the connected HID Host.
 *
 * @param pvParameters Unused, required by the FreeRTOS task signature.
 */
void hid_device_mouse_task(void *pvParameters);

#endif /* __APP_HID_DEVICE_MOUSE_H__ */
