/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Bluetooth Classic HID Device (mouse) example.
 *
 * Ported from the upstream Zephyr sample samples/bluetooth/classic/hid_device
 * (zephyrproject-rtos/zephyr PR #109117). The HID protocol behavior is kept
 * as-is: full HID SDP service record, Report and Boot protocol modes, and the
 * complete bt_hid_device callback set.
 *
 * One deliberate difference: the upstream sample drives the cursor from the
 * Zephyr input subsystem (gpio-keys / INPUT_KEY_0..3), which does not exist in
 * this SDK. Instead this example generates motion itself, walking a sine table
 * so the host sees the cursor travel in a circle. No board buttons are needed.
 */

#include <errno.h>
#include <stddef.h>

#include "FreeRTOS.h"
#include "task.h"

#include "fsl_debug_console.h"

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/classic/classic.h>
#include <zephyr/bluetooth/classic/hid_device.h>
#include <zephyr/bluetooth/classic/sdp.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/l2cap.h>
#include <zephyr/settings/settings.h>
#include <zephyr/usb/class/hid.h>

#include "app_hid_device_mouse.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

#define HID_DEVICE_VERSION      0x0101U
#define HID_PARSER_VERSION      0x0111U
#define HID_DEVICE_SUBCLASS     0x80U /* Pointing device (mouse) */
#define HID_DEVICE_COUNTRY_CODE 0x21U
#define HID_PROTO_CONTROL       0x0011U
#define HID_PROTO_INTERRUPT     0x0013U

#define HID_LANG_ID_ENGLISH 0x0409U
#define HID_LANG_ID_OFFSET  0x0100U

#define HID_SUPERVISION_TIMEOUT  1000
#define HID_SSR_HOST_MAX_LATENCY 240
#define HID_SSR_HOST_MIN_TIMEOUT 0

/* Byte indices and length of the Report Protocol mouse input report. The layout
 * matches HID_MOUSE_REPORT_DESC() below: buttons + X + Y + wheel. That
 * descriptor declares no Report ID, so Report Protocol reports carry no ID
 * byte. Boot Protocol is different, see HID_BOOT_MOUSE_* below.
 */
enum mouse_report_idx
{
    MOUSE_BTN_REPORT_IDX   = 0,
    MOUSE_X_REPORT_IDX     = 1,
    MOUSE_Y_REPORT_IDX     = 2,
    MOUSE_WHEEL_REPORT_IDX = 3,
    MOUSE_REPORT_COUNT     = 4,
};

/* Boot Protocol Mode mouse report. Unlike Report Protocol, the HID spec
 * (v1.1.2, 3.3.2 and Table 3.15) mandates a leading Report ID for boot reports:
 * a mouse boot report is 4 octets, Report ID 2 followed by the standard 3-octet
 * boot report (buttons + X + Y).
 */
#define HID_BOOT_MOUSE_REPORT_ID  0x02U
#define HID_BOOT_MOUSE_REPORT_LEN 4U

/* Cursor animation. The example walks a 16-entry sine table once per report so
 * the pointer traces a circle; 100 ms between reports gives the 10 Hz rate used
 * by the upstream sample and a full revolution every 1.6 s.
 */
#define MOUSE_MOVE_PERIOD_MS 100U
#define MOUSE_MOVE_STEPS     16U
#define MOUSE_MOVE_RADIUS    8

NET_BUF_POOL_FIXED_DEFINE(
    hid_tx_pool, 2, BT_L2CAP_BUF_SIZE(CONFIG_BT_L2CAP_TX_MTU), CONFIG_BT_CONN_TX_USER_DATA_SIZE, NULL);

/*******************************************************************************
 * Variables
 ******************************************************************************/

/* HID callbacks run in the Bluetooth RX thread while the animation runs in the
 * application task. The instance below is only written from the callbacks and
 * read from the send path; bt_hid_device_input_report() rejects a stale instance
 * with -ENOTCONN, so no extra locking is needed.
 */
static struct bt_hid_device *default_hid;

/* Protocol mode negotiated with the host. The HID spec defaults to Report
 * Protocol Mode, and there is no API to query the stack, so the application
 * tracks the mode itself from the Set_Protocol callback.
 */
static bool hid_boot_mode;

/* Deferred Virtual Cable Unplug bookkeeping, see hid_vc_unplug_cb() */
static bool vcu_unplug_pending;
static bt_addr_t vcu_peer;

/* Standard mouse report descriptor from the HID class helpers. It declares two
 * buttons and relative X/Y/wheel with no Report ID, matching the input report
 * built in send_mouse_report().
 */
static const uint8_t mouse_descriptor[] = HID_MOUSE_REPORT_DESC(2);

/* One quadrant-symmetric sine table scaled to MOUSE_MOVE_RADIUS. Index i gives
 * the X delta; the Y delta is the same table a quarter turn out of phase, which
 * is what turns the two relative axes into a circle.
 */
static const int8_t mouse_sine_table[MOUSE_MOVE_STEPS] = {
    0, 3, 6, 7, 8, 7, 6, 3, 0, -3, -6, -7, -8, -7, -6, -3,
};

/* clang-format off */
static struct bt_sdp_attribute hid_attrs[] = {
    BT_SDP_NEW_SERVICE,
    BT_SDP_LIST(
        BT_SDP_ATTR_SVCLASS_ID_LIST,
        BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 3),
        BT_SDP_DATA_ELEM_LIST(
        {
            BT_SDP_TYPE_SIZE(BT_SDP_UUID16),
            BT_SDP_ARRAY_16(BT_SDP_HID_SVCLASS)
        }
        )
    ),
    BT_SDP_LIST(
        BT_SDP_ATTR_PROTO_DESC_LIST,
        BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 13),
        BT_SDP_DATA_ELEM_LIST(
        {
            BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 6),
            BT_SDP_DATA_ELEM_LIST(
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UUID16),
                BT_SDP_ARRAY_16(BT_SDP_PROTO_L2CAP)
            },
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UINT16),
                BT_SDP_ARRAY_16(HID_PROTO_CONTROL)
            }
            )
        },
        {
            BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 3),
            BT_SDP_DATA_ELEM_LIST(
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UUID16),
                BT_SDP_ARRAY_16(BT_SDP_PROTO_HID)
            }
            )
        },
        )
    ),
    BT_SDP_LIST(
        BT_SDP_ATTR_PROFILE_DESC_LIST,
        BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 8),
        BT_SDP_DATA_ELEM_LIST(
        {
            BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 6),
            BT_SDP_DATA_ELEM_LIST(
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UUID16),
                BT_SDP_ARRAY_16(BT_SDP_HID_SVCLASS)
            },
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UINT16),
                BT_SDP_ARRAY_16(HID_DEVICE_VERSION)
            }
            )
        }
        )
    ),
    BT_SDP_LIST(
        BT_SDP_ATTR_ADD_PROTO_DESC_LIST,
        BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 15),
        BT_SDP_DATA_ELEM_LIST(
        {
            BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 13),
            BT_SDP_DATA_ELEM_LIST(
            {
                BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 6),
                BT_SDP_DATA_ELEM_LIST(
                {
                    BT_SDP_TYPE_SIZE(BT_SDP_UUID16),
                    BT_SDP_ARRAY_16(BT_SDP_PROTO_L2CAP)
                },
                {
                    BT_SDP_TYPE_SIZE(BT_SDP_UINT16),
                    BT_SDP_ARRAY_16(HID_PROTO_INTERRUPT)
                }
                )
            },
            {
                BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 3),
                BT_SDP_DATA_ELEM_LIST(
                {
                    BT_SDP_TYPE_SIZE(BT_SDP_UUID16),
                    BT_SDP_ARRAY_16(BT_SDP_PROTO_HID)
                }
                )
            }
            )
        }
        )
    ),
    BT_SDP_SERVICE_NAME("HID Mouse"),
    {
        BT_SDP_ATTR_HID_DEVICE_RELEASE_NUMBER,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT16), BT_SDP_ARRAY_16(HID_DEVICE_VERSION) }
    },
    {
        BT_SDP_ATTR_HID_PARSER_VERSION,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT16), BT_SDP_ARRAY_16(HID_PARSER_VERSION) }
    },
    {
        BT_SDP_ATTR_HID_DEVICE_SUBCLASS,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT8), BT_SDP_ARRAY_8(HID_DEVICE_SUBCLASS) }
    },
    {
        BT_SDP_ATTR_HID_COUNTRY_CODE,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT8), BT_SDP_ARRAY_8(HID_DEVICE_COUNTRY_CODE) }
    },
    {
        BT_SDP_ATTR_HID_VIRTUAL_CABLE,
        { BT_SDP_TYPE_SIZE(BT_SDP_BOOL), BT_SDP_ARRAY_8(0x01) }
    },
    {
        BT_SDP_ATTR_HID_RECONNECT_INITIATE,
        { BT_SDP_TYPE_SIZE(BT_SDP_BOOL), BT_SDP_ARRAY_8(0x01) }
    },
    BT_SDP_LIST(
        BT_SDP_ATTR_HID_DESCRIPTOR_LIST,
        BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ16, sizeof(mouse_descriptor) + 8),
        BT_SDP_DATA_ELEM_LIST(
        {
            BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ16, sizeof(mouse_descriptor) + 5),
            BT_SDP_DATA_ELEM_LIST(
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UINT8),
                BT_SDP_ARRAY_8(0x22),
            },
            {
                BT_SDP_TYPE_SIZE_VAR(BT_SDP_TEXT_STR16, sizeof(mouse_descriptor)),
                mouse_descriptor,
            }
            )
        }
        )
    ),
    BT_SDP_LIST(
        BT_SDP_ATTR_HID_LANG_ID_BASE_LIST,
        BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 8),
        BT_SDP_DATA_ELEM_LIST(
        {
            BT_SDP_TYPE_SIZE_VAR(BT_SDP_SEQ8, 6),
            BT_SDP_DATA_ELEM_LIST(
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UINT16),
                BT_SDP_ARRAY_16(HID_LANG_ID_ENGLISH),
            },
            {
                BT_SDP_TYPE_SIZE(BT_SDP_UINT16),
                BT_SDP_ARRAY_16(HID_LANG_ID_OFFSET),
            }
            ),
        }
        )
    ),
    {
        BT_SDP_ATTR_HID_BOOT_DEVICE,
        { BT_SDP_TYPE_SIZE(BT_SDP_BOOL), BT_SDP_ARRAY_8(0x01) }
    },
    {
        BT_SDP_ATTR_HID_PROFILE_VERSION,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT16), BT_SDP_ARRAY_16(HID_DEVICE_VERSION) }
    },
    {
        BT_SDP_ATTR_HID_BATTERY_POWER,
        { BT_SDP_TYPE_SIZE(BT_SDP_BOOL), BT_SDP_ARRAY_8(0x01) }
    },
    {
        BT_SDP_ATTR_HID_REMOTE_WAKEUP,
        { BT_SDP_TYPE_SIZE(BT_SDP_BOOL), BT_SDP_ARRAY_8(0x01) }
    },
    {
        BT_SDP_ATTR_HID_NORMALLY_CONNECTABLE,
        { BT_SDP_TYPE_SIZE(BT_SDP_BOOL), BT_SDP_ARRAY_8(0x01) }
    },
    {
        BT_SDP_ATTR_HID_SUPERVISION_TIMEOUT,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT16), BT_SDP_ARRAY_16(HID_SUPERVISION_TIMEOUT) }
    },
    {
        BT_SDP_ATTR_HID_SSR_HOST_MAX_LATENCY,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT16), BT_SDP_ARRAY_16(HID_SSR_HOST_MAX_LATENCY) }
    },
    {
        BT_SDP_ATTR_HID_SSR_HOST_MIN_TIMEOUT,
        { BT_SDP_TYPE_SIZE(BT_SDP_UINT16), BT_SDP_ARRAY_16(HID_SSR_HOST_MIN_TIMEOUT) }
    },
};
/* clang-format on */

static struct bt_sdp_record hid_rec = BT_SDP_RECORD(hid_attrs);

/*******************************************************************************
 * Code
 ******************************************************************************/

static void send_mouse_report(const uint8_t report[MOUSE_REPORT_COUNT])
{
    struct net_buf *buf;
    int err;

    if (default_hid == NULL)
    {
        return;
    }

    buf = bt_hid_device_create_pdu(&hid_tx_pool);
    if (buf == NULL)
    {
        PRINTF("Failed to allocate HID PDU\r\n");
        return;
    }

    /* Report Protocol sends buttons + X + Y + wheel with no Report ID. Boot
     * Protocol prepends Report ID 2 and drops the wheel byte, so it carries
     * the ID plus buttons + X + Y (HID spec v1.1.2, 3.3.2).
     */
    if (hid_boot_mode)
    {
        net_buf_add_u8(buf, HID_BOOT_MOUSE_REPORT_ID);
        net_buf_add_mem(buf, report, 3);
    }
    else
    {
        net_buf_add_mem(buf, report, MOUSE_REPORT_COUNT);
    }

    err = bt_hid_device_input_report(default_hid, buf);
    if (err != 0)
    {
        PRINTF("Failed to send input report (err %d)\r\n", err);
        net_buf_unref(buf);
    }
}

/* Generate one step of the automatic cursor motion. The upstream sample takes
 * its deltas from board buttons through the Zephyr input subsystem; that
 * subsystem does not exist here, so the deltas come from a sine table instead.
 * Feeding the table to X and the same table a quarter period later to Y turns
 * the two relative axes into a circular path on the host screen.
 */
static void mouse_animate_step(void)
{
    static uint8_t step;
    uint8_t report[MOUSE_REPORT_COUNT] = {0};

    report[MOUSE_X_REPORT_IDX] = (uint8_t)mouse_sine_table[step];
    report[MOUSE_Y_REPORT_IDX] = (uint8_t)mouse_sine_table[(step + (MOUSE_MOVE_STEPS / 4U)) % MOUSE_MOVE_STEPS];

    step = (uint8_t)((step + 1U) % MOUSE_MOVE_STEPS);

    send_mouse_report(report);
}

static void hid_connected_cb(struct bt_hid_device *hid)
{
    PRINTF("HID connected\r\n");

    default_hid = hid;

    /* A new connection starts in Report Protocol Mode */
    hid_boot_mode = false;
}

static void hid_disconnected_cb(struct bt_hid_device *hid)
{
    ARG_UNUSED(hid);

    PRINTF("HID disconnected\r\n");

    default_hid = NULL;

    if (vcu_unplug_pending)
    {
        vcu_unplug_pending = false;
        bt_br_unpair(&vcu_peer);
    }
}

static int hid_set_report_cb(struct bt_hid_device *hid, uint8_t type, struct net_buf *buf)
{
    ARG_UNUSED(hid);

    /* A mouse has no state the host needs to push, so this example only logs
     * the payload and accepts it. A device with OUTPUT or FEATURE reports
     * would instead validate the type against its descriptor, reject the ones
     * it does not declare, and apply the rest.
     */
    PRINTF("Set Report: type %u len %u\r\n", type, buf->len);

    return 0;
}

static int hid_get_report_cb(
    struct bt_hid_device *hid, uint8_t type, bool size_present, struct net_buf *req, struct net_buf *rsp)
{
    /* Idle mouse report. Report Protocol carries buttons + X + Y + wheel with
     * no Report ID; Boot Protocol carries Report ID 2 followed by
     * buttons + X + Y (HID spec v1.1.2, 3.3.2 and Table 3.15).
     */
    static const uint8_t report[]      = {0x00, 0x00, 0x00, 0x00};
    static const uint8_t boot_report[] = {HID_BOOT_MOUSE_REPORT_ID, 0x00, 0x00, 0x00};
    uint16_t buffer_size               = 0;
    const uint8_t *data;
    uint16_t len;

    ARG_UNUSED(hid);

    if (size_present)
    {
        if (req->len < sizeof(buffer_size))
        {
            return -EINVAL;
        }

        buffer_size = net_buf_pull_le16(req);
    }

    PRINTF("Get Report: type %u size %u\r\n", type, buffer_size);

    /* The mouse descriptor above declares INPUT reports only */
    if (type != BT_HID_REPORT_TYPE_INPUT)
    {
        /* Mapped to ERR_INVALID_PARAMETER by the stack */
        return -EINVAL;
    }

    if (hid_boot_mode)
    {
        data = boot_report;
        len  = (uint16_t)sizeof(boot_report);
    }
    else
    {
        data = report;
        len  = (uint16_t)sizeof(report);
    }

    /* When the Size bit is set the response must not exceed BufferSize */
    if (size_present)
    {
        if (buffer_size == 0U)
        {
            return -EINVAL;
        }

        len = MIN(len, buffer_size);
    }

    if (len > net_buf_tailroom(rsp))
    {
        return -ENOMEM;
    }

    /* The stack prepends the HIDP DATA header and sends the response once this
     * callback returns 0.
     */
    net_buf_add_mem(rsp, data, len);

    return 0;
}

static int hid_set_protocol_cb(struct bt_hid_device *hid, uint8_t protocol)
{
    ARG_UNUSED(hid);

    PRINTF("Set Protocol: %s\r\n", protocol == BT_HID_PROTOCOL_BOOT_MODE ? "Boot" : "Report");

    hid_boot_mode = (protocol == BT_HID_PROTOCOL_BOOT_MODE);

    return 0;
}

static void hid_vc_unplug_cb(struct bt_hid_device *hid)
{
    struct bt_conn *conn = bt_hid_device_get_conn(hid);

    PRINTF("Virtual cable unplug\r\n");

    /* The bonding information for the peer that requested the unplug has to be
     * destroyed. Defer it to the disconnected callback: bt_br_unpair() drops
     * the ACL, so unpairing here would tear down the still-open HID channels
     * out of order.
     */
    if (conn != NULL)
    {
        bt_addr_copy(&vcu_peer, bt_conn_get_dst_br(conn));
        vcu_unplug_pending = true;
        bt_conn_unref(conn);
    }
}

static void hid_suspend_cb(struct bt_hid_device *hid, bool suspended)
{
    ARG_UNUSED(hid);

    PRINTF("HID Host %s\r\n", suspended ? "suspended" : "exit suspend");
}

static const struct bt_hid_device_cb hid_cb = {
    .connected    = hid_connected_cb,
    .disconnected = hid_disconnected_cb,
    .set_report   = hid_set_report_cb,
    .get_report   = hid_get_report_cb,
    .set_protocol = hid_set_protocol_cb,
    /* A mouse has no output report, so no output_report callback */
    .vc_unplug = hid_vc_unplug_cb,
    .suspend   = hid_suspend_cb,
};

static void connected(struct bt_conn *conn, uint8_t err)
{
    ARG_UNUSED(conn);

    if (err != 0)
    {
        PRINTF("Connection failed (err 0x%02x)\r\n", err);
        return;
    }

    PRINTF("Connected\r\n");
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    ARG_UNUSED(conn);

    PRINTF("Disconnected (reason 0x%02x)\r\n", reason);
}

static void security_changed(struct bt_conn *conn, bt_security_t level, enum bt_security_err err)
{
    char addr[BT_ADDR_STR_LEN];

    bt_addr_to_str(bt_conn_get_dst_br(conn), addr, sizeof(addr));

    PRINTF("Security changed: %s level %u (err %d)\r\n", addr, level, err);
}

static struct bt_conn_cb conn_callbacks = {
    .connected        = connected,
    .disconnected     = disconnected,
    .security_changed = security_changed,
};

/* Registers everything the HID Device needs once the stack is up, then makes
 * the device connectable and discoverable. Returns 0 when the device is ready
 * to accept a HID Host.
 */
static int hid_device_mouse_setup(void)
{
    int err;

    if (IS_ENABLED(CONFIG_SETTINGS))
    {
        settings_load();
    }

    PRINTF("Bluetooth initialized\r\n");

    err = bt_conn_cb_register(&conn_callbacks);
    if (err != 0)
    {
        PRINTF("Failed to register connection callbacks (err %d)\r\n", err);
        return err;
    }

    err = bt_hid_device_register(&hid_cb);
    if (err != 0)
    {
        PRINTF("HID register failed (err %d)\r\n", err);
        return err;
    }

    err = bt_sdp_register_service(&hid_rec);
    if (err != 0)
    {
        PRINTF("SDP register failed (err %d)\r\n", err);
        return err;
    }

    err = bt_br_set_connectable(true, NULL);
    if (err != 0)
    {
        PRINTF("Set connectable failed (err %d)\r\n", err);
        return err;
    }

    err = bt_br_set_discoverable(true, false);
    if (err != 0)
    {
        PRINTF("Set discoverable failed (err %d)\r\n", err);
        return err;
    }

    PRINTF("HID Mouse Device ready, waiting for connections...\r\n");

    return 0;
}

void hid_device_mouse_task(void *pvParameters)
{
    int err;

    ARG_UNUSED(pvParameters);

    PRINTF("Bluetooth HID Device Mouse demo\r\n");

    err = bt_enable(NULL);
    if (err != 0)
    {
        PRINTF("Bluetooth init failed (err %d)\r\n", err);
        vTaskDelete(NULL);
        return;
    }

    err = hid_device_mouse_setup();
    if (err != 0)
    {
        vTaskDelete(NULL);
        return;
    }

    /* Feed the host one input report per period while a HID connection exists.
     * default_hid is set and cleared from the Bluetooth RX thread; a stale
     * instance is rejected by bt_hid_device_input_report() with -ENOTCONN, so
     * the plain read here is safe.
     */
    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(MOUSE_MOVE_PERIOD_MS));

        if (default_hid != NULL)
        {
            mouse_animate_step();
        }
    }
}
