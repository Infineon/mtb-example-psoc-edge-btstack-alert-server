/******************************************************************************
* File Name: bt_app_ans.c
*
* Description:
* This is the source code for the LE Alert Notification Server Example
*
* Related Document: See README.md
*
******************************************************************************/

/*******************************************************************************
* Includes
******************************************************************************/
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "cy_retarget_io.h"
#include <inttypes.h>
#include "wiced_bt_cfg.h"
#include "bt_app_ans.h"
#include "uart_task.h"
#include "retarget_io_init.h"

/*******************************************************************************
* Macros
******************************************************************************/
#define ANS_CLIENT_NAME                     "ANC"
#define MAX_KEY_SIZE                        (0x10U)
#define DEFAULT_CONNECTION_ID               (0U)

/*******************************************************************************
* Global Variables
******************************************************************************/
const char *p_ans_client_name = ANS_CLIENT_NAME;
bt_app_ans_cb_t ans_app_cb; /* Application Control block */

/*******************************************************************************
* Function Definitions
******************************************************************************/

/*******************************************************************************
* Function Name : bt_app_ans_find_attr_by_handle
* *****************************************************************************
* Summary :
*    Find attribute description by handle
*
* Parameters:
*    handle:    handle to look up
*
* Return:
*    gatt_db_lookup_table_t:   pointer containing handle data
******************************************************************************/
static gatt_db_lookup_table_t *bt_app_ans_find_attr_by_handle(uint16_t handle)
{
    int i;
    gatt_db_lookup_table_t *attrRec = NULL;

    for (i = 0; i < app_gatt_db_ext_attr_tbl_size; i++)
    {
        if (handle == app_gatt_db_ext_attr_tbl[i].handle)
        {
            attrRec = &app_gatt_db_ext_attr_tbl[i];
            break;
        }
    }
    return attrRec;
}

/*******************************************************************************
* Function Name : bt_app_ans_handle_set_supported_new_alert_categories
* *****************************************************************************
* Summary :
*    This function is sets the selected new alert categories
*
* Parameters:
*    p_data: 2 byte data containing the Bit fields pertaining to the Categories
*    length: length of the data
*
* Return:
*    uint16_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
******************************************************************************/
uint16_t bt_app_ans_handle_set_supported_new_alert_categories(uint16_t p_data,
        uint8_t length)
{
    uint16_t conn_id = ans_app_cb.conn_id;
    uint16_t supported_new_alert_cat;
    wiced_bt_gatt_status_t status = WICED_BT_GATT_ILLEGAL_PARAMETER;

    if (ans_app_cb.conn_id)
    {
        WICED_BT_TRACE("Request unsupported. ANS connected with ANC.\n"
                " Connection Id: %d\n", ans_app_cb.conn_id);
        status = WICED_BT_GATT_WRONG_STATE;
    }
    else
    {
        if (LEN_2_BYTE == length)
        {
            WICED_BT_TRACE("Setting New Alert Categories: 0x%X\n", p_data);
            supported_new_alert_cat = p_data;

            /* Make sure user sets choice only in supported categories */
            /* supported_new_alert_cat &= ans_app_cb.current_enabled_alert_cat;*/
            wiced_bt_ans_set_supported_new_alert_categories(conn_id, supported_new_alert_cat);
            status = WICED_BT_GATT_SUCCESS;
        }
    }

    return status;
}

/*******************************************************************************
* Function Name : bt_app_ans_handle_set_supported_unread_alert_categories
* *****************************************************************************
* Summary :
*    This function is sets the selected unread alert categories
*
* Parameters:
*    p_data: 2 byte data containing the Bit fields pertaining to the Categories
*    length: length of the data
*
* Return:
*    uint16_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
******************************************************************************/
uint16_t bt_app_ans_handle_set_supported_unread_alert_categories(uint16_t p_data,
        uint8_t length)
{
    uint16_t conn_id = ans_app_cb.conn_id;
    uint16_t supported_unread_alert_cat = 0;
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_ILLEGAL_PARAMETER;

    if (DEFAULT_CONNECTION_ID != ans_app_cb.conn_id)
    {
        WICED_BT_TRACE("Request unsupported. ANS connected with ANC.\n"
                "Connection Id: %d\n", ans_app_cb.conn_id);
        gatt_status = WICED_BT_GATT_WRONG_STATE;
    }
    else
    {
        if (LEN_2_BYTE == length)
        {
            WICED_BT_TRACE("Setting Unread Alert Categories: 0x%X\n", p_data);
            supported_unread_alert_cat = p_data;

            /* Make sure user sets choice only in supported categories */
            /* supported_unread_alert_cat &= ans_app_cb.current_enabled_alert_cat; */
            wiced_bt_ans_set_supported_unread_alert_categories(conn_id,
                    supported_unread_alert_cat);
            gatt_status = WICED_BT_GATT_SUCCESS;
        }
    }

    return gatt_status;
}

/*******************************************************************************
* Function Name : bt_app_ans_handle_generate_alert
* *****************************************************************************
* Summary :
*    This function generates alert in the chosen category depending on the
*    Alert Control point written by the Client
*
* Parameters:
*    p_data: 1 byte data containing alert category
*    len: length of the data
*
* Return:
*    uint16_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
******************************************************************************/
uint16_t bt_app_ans_handle_generate_alert(uint8_t p_data, uint8_t len)
{
    uint16_t conn_id = ans_app_cb.conn_id;
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_SUCCESS;

    if (DEFAULT_CONNECTION_ID == ans_app_cb.conn_id)
    {
        WICED_BT_TRACE("Generate alert failed: Service not connected \n");
        gatt_status = WICED_BT_GATT_WRONG_STATE;
    }
    else if (LEN_1_BYTE == len)
    {
        gatt_status = wiced_bt_ans_process_and_send_new_alert(conn_id, p_data);
        if (gatt_status == WICED_BT_GATT_SUCCESS)
        {
            gatt_status = wiced_bt_ans_process_and_send_unread_alert(conn_id, p_data);
            if (gatt_status != WICED_BT_GATT_SUCCESS)
            {
                WICED_BT_TRACE("Unread Alert Send Error 0x%X \n", gatt_status);
            }
        }
        else
        {
            WICED_BT_TRACE("New Alert Send Error 0x%X \n", gatt_status);
        }
    }
    else
    {
        gatt_status = WICED_BT_GATT_ILLEGAL_PARAMETER;
    }

    return gatt_status;
}

/*******************************************************************************
* Function Name : bt_app_ans_handle_clear_alert
* *****************************************************************************
* Summary :
*    This function clears alert in the chosen category
*
* Parameters:
*    p_data: 1 byte data containing alert category
*    len: length of the data
*
* Return:
*    uint16_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
******************************************************************************/
uint16_t bt_app_ans_handle_clear_alert(uint8_t p_data, uint8_t len)
{
    uint16_t conn_id = ans_app_cb.conn_id;
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_SUCCESS;

    if (LEN_1_BYTE == len)
    {
        if (wiced_bt_ans_clear_alerts(conn_id, p_data) != WICED_TRUE)
        {
            gatt_status = WICED_BT_GATT_ERROR;
        }
    }
    else
    {
        gatt_status = WICED_BT_GATT_ILLEGAL_PARAMETER;
    }

    return gatt_status;
}

/*******************************************************************************
* Function Name: bt_app_ans_scan_result_cback
*******************************************************************************
* Summary:
*   This function handles the scan results and attempt to connect to ANS client.
*
* Parameters:
*   p_scan_result :Result with details after Scanning
*   p_adv_data    : Pointer to Advertising data
*
* Return:
*  None
*
******************************************************************************/
static void bt_app_ans_scan_result_cback(wiced_bt_ble_scan_results_t *p_scan_result,
        uint8_t *p_adv_data)
{
    wiced_result_t status;
    wiced_bool_t ret_status;
    uint8_t length;
    uint8_t *p_data;

    if ((p_scan_result) && (p_adv_data))
    {
        /* Advertisement data from clinet should have client complete name. */
        p_data = wiced_bt_ble_check_advertising_data(p_adv_data,
                BTM_BLE_ADVERT_TYPE_NAME_COMPLETE, &length);

        /* Check if  the client name is there in the advertisement. */
        if ((NULL == p_data) || (length != strlen(p_ans_client_name)) ||
                (memcmp(p_data, p_ans_client_name, strlen(p_ans_client_name)) != 0))
        {
            return;
        }

        WICED_BT_TRACE("Found ANS client : ");

        if(ENABLE_BT_VERBOSE_LOGS)
        {
            print_bd_address(p_scan_result->remote_bd_addr);
        }

        /* Stop the scan since the desired device is found */
        status = wiced_bt_ble_scan(BTM_BLE_SCAN_TYPE_NONE, WICED_TRUE, bt_app_ans_scan_result_cback);

        WICED_BT_TRACE("Scan off status 0x%X\n", status);

        /* Initiate the connection */
        ret_status = wiced_bt_gatt_le_connect(p_scan_result->remote_bd_addr,
                p_scan_result->ble_addr_type, BLE_CONN_MODE_HIGH_DUTY, TRUE);

        WICED_BT_TRACE("wiced_bt_gatt_connect status 0x%X\n", ret_status);
    }
    else
    {
        WICED_BT_TRACE("Scan completed.\n");
    }
}

/*******************************************************************************
* Function Name : bt_app_ans_start_scan_connect
* *****************************************************************************
* Summary :
*    Does BLE Scan and connects to the device that is advertising as ANC
*
* Parameters:
*    None
*
* Return:
*    uint16_t: Status of the operation. Refer to list of wiced_result_t.
******************************************************************************/
uint16_t bt_app_ans_start_scan_connect(void)
{
    wiced_result_t result = WICED_BT_BUSY;

    /* Start scan to find ANS Client */
    if ((wiced_bt_ble_get_current_scan_state() == BTM_BLE_SCAN_TYPE_NONE) &&
            (ans_app_cb.conn_id == DEFAULT_CONNECTION_ID))
    {
        result = wiced_bt_ble_scan(BTM_BLE_SCAN_TYPE_HIGH_DUTY, WICED_TRUE,
                bt_app_ans_scan_result_cback);
        WICED_BT_TRACE("BLE Scan Start Status: 0x%X \n", result);
        if (WICED_BT_PENDING)
        {
            result = WICED_BT_SUCCESS;
        }
    }
    return result;
}

/*******************************************************************************
* Function Name : bt_app_ans_disconnect
* *****************************************************************************
* Summary :
*    This function clears alert in the chosen category
*
* Parameters:
*    None
*
* Return:
*    uint16_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
******************************************************************************/
uint16_t bt_app_ans_disconnect(void)
{
    return wiced_bt_gatt_disconnect(ans_app_cb.conn_id);
}

/*******************************************************************************
* Function Name: bt_app_ans_management_callback
*******************************************************************************
* Summary:
*   This is a Bluetooth stack event handler function to receive management
*   events from the LE stack and process as per the application.
*
* Parameters:
*   wiced_bt_management_evt_t event             : LE event code of one byte
*                                                 length
*   wiced_bt_management_evt_data_t *p_event_data: Pointer to LE management
*                                                 event structures
*
* Return:
*  wiced_result_t: Error code from WICED_RESULT_LIST or BT_RESULT_LIST
*
******************************************************************************/
wiced_result_t bt_app_ans_management_callback(wiced_bt_management_evt_t event,
        wiced_bt_management_evt_data_t *p_event_data)
{
    wiced_bt_device_address_t bda = {0};
    wiced_bt_ble_advert_mode_t *p_adv_mode = NULL;
    wiced_bt_gatt_status_t result = WICED_BT_SUCCESS;
    wiced_bt_device_link_keys_t link_keys;
    uint8_t *p_keys;

    memset(&link_keys, 0, sizeof(link_keys)); //initializing link keys

    WICED_BT_TRACE("BT APP ANS Management Event: 0x%X %s\n", event,
            (char *)get_btm_event_name(event));
    switch (event)
    {
    case BTM_ENABLED_EVT:
     
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        /* Bluetooth Controller and Host Stack Enabled */
        if (WICED_BT_SUCCESS == p_event_data->enabled.status)
        {
            wiced_bt_dev_read_local_addr(bda);

            printf("Local Bluetooth Address (PSOC kit): ");
            print_bd_address(bda);
            /* Perform application-specific initialization */
            ans_application_init();
        }
        else
        {
            WICED_BT_TRACE("Bluetooth Enable Failed \n");
        }
        break;

    case BTM_DISABLED_EVT:
        WICED_BT_TRACE("Bluetooth Disabled \n");
        break;

    case BTM_PAIRING_IO_CAPABILITIES_BLE_REQUEST_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        p_event_data->pairing_io_capabilities_ble_request.local_io_cap = BTM_IO_CAPABILITIES_NONE;
        p_event_data->pairing_io_capabilities_ble_request.oob_data = BTM_OOB_NONE;
        p_event_data->pairing_io_capabilities_ble_request.auth_req = BTM_LE_AUTH_REQ_SC_BOND;
        p_event_data->pairing_io_capabilities_ble_request.max_key_size = MAX_KEY_SIZE;
        p_event_data->pairing_io_capabilities_ble_request.init_keys =
                BTM_LE_KEY_PENC | BTM_LE_KEY_PID | BTM_LE_KEY_PCSRK | BTM_LE_KEY_LENC;
        p_event_data->pairing_io_capabilities_ble_request.resp_keys =
                BTM_LE_KEY_PENC | BTM_LE_KEY_PID | BTM_LE_KEY_PCSRK | BTM_LE_KEY_LENC;
        break;

    case BTM_PAIRING_COMPLETE_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        WICED_BT_TRACE("Pairing Complete: %d",
                p_event_data->pairing_complete.pairing_complete_info.ble.reason);
        break;

    case BTM_ENCRYPTION_STATUS_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        WICED_BT_TRACE("Encryption Status Event: result 0x%X, BDA: ",
                p_event_data->encryption_status.result);
        if(ENABLE_BT_VERBOSE_LOGS)
        {
            print_bd_address(p_event_data->encryption_status.bd_addr);
        }
        break;

    case BTM_SECURITY_REQUEST_EVT:
        if (p_event_data == NULL)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        wiced_bt_ble_security_grant(p_event_data->security_request.bd_addr,
                WICED_BT_SUCCESS);
        break;

    case BTM_PAIRED_DEVICE_LINK_KEYS_UPDATE_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        WICED_BT_TRACE("Paired device link key size: 0x%X, BDA: ",
                sizeof(wiced_bt_device_link_keys_t));

        if(ENABLE_BT_VERBOSE_LOGS)
        {
            print_bd_address(p_event_data->paired_device_link_keys_update.bd_addr);
        }

        /* save device keys to NVRAM */
        if (CY_RSLT_SUCCESS == app_bt_save_device_link_keys(
                &(p_event_data->paired_device_link_keys_update)))
        {
            printf("Successfully Bonded to ");
            print_bd_address(p_event_data->paired_device_link_keys_update.bd_addr);
        }
        else
        {
            printf("Failed to bond! \n");
        }
        break;

    case BTM_PAIRED_DEVICE_LINK_KEYS_REQUEST_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        WICED_BT_TRACE("Paired device link key size: %u, BDA: ",
                sizeof(wiced_bt_device_link_keys_t));
        if(ENABLE_BT_VERBOSE_LOGS)
        {
            print_bd_address(p_event_data->paired_device_link_keys_request.bd_addr);
        }
        p_keys = (uint8_t *)&p_event_data->paired_device_link_keys_request;
        result = app_bt_save_device_link_keys(&link_keys);
        /* Break if link key retrieval is failed or link key is not available. */
        if (WICED_SUCCESS != result)
        {
            result = WICED_BT_ERROR;
            WICED_BT_TRACE("\n Reading keys from NVRAM failed or link key not available.");
            break;
        }

        WICED_BT_TRACE("Keys read from NVRAM ");
        WICED_BT_TRACE("Result: 0x%X \n", result);

        /* Compare the BDA */
        if (memcmp(&(link_keys.bd_addr), &(p_event_data->paired_device_link_keys_request.bd_addr),
                !sizeof(wiced_bt_device_address_t)))
        {
            memcpy(p_keys, (uint8_t *)&link_keys, sizeof(wiced_bt_device_link_keys_t));
            result = WICED_SUCCESS;
        }
        else
        {
            result = WICED_BT_ERROR;
            WICED_BT_TRACE("Key retrieval failure\n");
        }
        break;

    case BTM_LOCAL_IDENTITY_KEYS_UPDATE_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        /* Update of local privacy keys - save to NVRAM */
        if (CY_RSLT_SUCCESS != app_bt_save_local_identity_key(p_event_data->local_identity_keys_update))
        {
            result = WICED_BT_ERROR;
        }

        break;

    case BTM_LOCAL_IDENTITY_KEYS_REQUEST_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }

        /* Read Local Identity Resolution Keys if present in NVRAM*/
        if(CY_RSLT_SUCCESS == app_bt_read_local_identity_keys())
        {
            memcpy(&(p_event_data->local_identity_keys_request),
                    &(identity_keys), sizeof(wiced_bt_local_identity_keys_t));
            WICED_BT_TRACE("Local Identity keys\n");
            if(ENABLE_BT_VERBOSE_LOGS)
            {
                print_array(&identity_keys,
                        sizeof(wiced_bt_local_identity_keys_t));
            }
            result = WICED_BT_SUCCESS;
        }
        else
        {
            result = WICED_BT_ERROR;
        }
        break;

    case BTM_BLE_SCAN_STATE_CHANGED_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        WICED_BT_TRACE("Scan State Change: 0x%X\n", p_event_data->ble_scan_state_changed);
        break;

    case BTM_BLE_ADVERT_STATE_CHANGED_EVT:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        /* Advertisement State Changed */
        p_adv_mode = &p_event_data->ble_advert_state_changed;
        WICED_BT_TRACE("Advertisement State Change: %s\n", get_bt_advert_mode_name(*p_adv_mode));

        if (BTM_BLE_ADVERT_OFF == *p_adv_mode)
        {
            /* Advertisement Stopped */
            WICED_BT_TRACE("Advertisement stopped\n");
        }
        else
        {
            /* Advertisement Started */
            WICED_BT_TRACE("Advertisement started\n");
        }
        break;

    case BTM_BLE_CONNECTION_PARAM_UPDATE:
        if (NULL == p_event_data)
        {
            WICED_BT_TRACE("Callback data pointer p_event_data is NULL \n");
            break;
        }
        WICED_BT_TRACE("Connection parameter update status:0x%X, Connection Interval: %u, \
                        Connection Latency: %u, Connection Timeout: %u\n",
                        p_event_data->ble_connection_param_update.status,
                        p_event_data->ble_connection_param_update.conn_interval,
                        p_event_data->ble_connection_param_update.conn_latency,
                        p_event_data->ble_connection_param_update.supervision_timeout);
        break;

    default:
        WICED_BT_TRACE("Unhandled Bluetooth Management Event: 0x%X %s\n", event,
                get_btm_event_name(event));
        break;
    }

    return (wiced_result_t)result;
}

/*******************************************************************************
* Function Name: bt_app_ans_connection_up
********************************************************************************
* Summary:
*   This function will be called when a connection is established
*
* Parameters:
*   p_conn_status  : Current status of the Connection

* Return:
*  None
*
*******************************************************************************/
static void bt_app_ans_connection_up(wiced_bt_gatt_connection_status_t *p_conn_status)
{
    wiced_bt_device_link_keys_t keys;
    wiced_result_t result;
    wiced_bt_ble_sec_action_type_t sec_act = BTM_BLE_SEC_ENCRYPT;

    memset(&keys, 0, sizeof(keys));

    if (TRUE == p_conn_status->connected)
    {
        printf("Connected to ANC \n");

        ans_app_cb.conn_id = p_conn_status->conn_id;

        /* Need to notify ANP Server library that the connection is up */
        wiced_bt_ans_connection_up(p_conn_status->conn_id);

        /* if the peer already paired with us initiate encryption instead waiting client to
        initiate*/
        if (app_bt_save_device_link_keys(&keys))
        {
            if (!memcmp(p_conn_status->bd_addr, keys.bd_addr, LOCAL_BDA_LEN))
            {
                result = wiced_bt_dev_set_encryption(keys.bd_addr,
                        BT_TRANSPORT_LE, &sec_act);
                WICED_BT_TRACE("Start Encryption result: 0x%X, BDA: ", result);
                if(ENABLE_BT_VERBOSE_LOGS)
                {
                    print_bd_address(keys.bd_addr);
                }

            }
        }
    }
    else
    {
        WICED_BT_TRACE("Connection to ANC failed \n");
    }
}

/*******************************************************************************
* Function Name: bt_app_ans_connection_down
********************************************************************************
* Summary:
*   This function will be called when connection goes down
*
* Parameters:
*   p_conn_status  : Current status of the Connection

* Return:
*  None
*
*******************************************************************************/
static void bt_app_ans_connection_down(wiced_bt_gatt_connection_status_t *p_conn_status)
{
    printf("Disconnected from ANC \n");

    /* tell library that connection is down */
    wiced_bt_ans_connection_down(p_conn_status->conn_id);

    ans_app_cb.conn_id = DEFAULT_CONNECTION_ID;
}

/*******************************************************************************
* Function Name: bt_app_ans_gatts_req_read_handler
*******************************************************************************
* Summary:
*   This function handles Read Requests received from the client device
*
* Parameters:
*   conn_id       Connection ID
*   opcode        LE GATT request type opcode
*   p_read_req    Pointer to read request containing the handle to read
*   len_req       length of data requested
*
* Return:
*   wiced_bt_gatt_status_t: See possible status codes in wiced_bt_gatt_status_e
*   in wiced_bt_gatt.h
*
******************************************************************************/
static wiced_bt_gatt_status_t bt_app_ans_gatts_req_read_handler(wiced_bt_gatt_opcode_t opcode,
        uint16_t conn_id,
        wiced_bt_gatt_read_t *p_data,
        uint16_t len_requested)
{
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_SUCCESS;
    int attr_len_to_copy;
    uint8_t *from;
    int to_send;
    gatt_db_lookup_table_t *attrRec;

    WICED_BT_TRACE("Read_handler: conn_id:0x%X hdl:0x%X offset:%u \n ", conn_id,
            p_data->handle, p_data->offset);

    if (NULL == (attrRec = bt_app_ans_find_attr_by_handle(p_data->handle)))
    {
        wiced_bt_gatt_server_send_error_rsp(conn_id, opcode, p_data->handle,
                WICED_BT_GATT_INVALID_HANDLE);
        WICED_BT_TRACE("Invalid Handle \n");
        gatt_status = WICED_BT_GATT_INVALID_HANDLE;
    }
    else
    {
        /* ANP server library takes care reading of ANS service characteristics */
        if ((p_data->handle >= HDLS_ANS) && (p_data->handle <= HDLC_ANS_ALERT_NOTIFICATION_CONTROL_POINT_VALUE))
        {
            WICED_BT_TRACE("Calling profile read\n");
            gatt_status = wiced_bt_ans_process_gatt_read_req(conn_id, p_data,
                    attrRec->p_data, &attrRec->cur_len);
            if (WICED_BT_GATT_SUCCESS != gatt_status)
            {
                wiced_bt_gatt_server_send_error_rsp(conn_id, opcode, p_data->handle,
                        gatt_status);
            }
        }
        else
        {
            attr_len_to_copy = attrRec->cur_len;
            if (p_data->offset >= attrRec->cur_len)
            {
                wiced_bt_gatt_server_send_error_rsp(conn_id, opcode, p_data->handle,
                        WICED_BT_GATT_INVALID_OFFSET);
                gatt_status = WICED_BT_GATT_INVALID_OFFSET;
            }
            else
            {
                to_send = attr_len_to_copy - p_data->offset;
                from = ((uint8_t *)attrRec->p_data) + p_data->offset;
                WICED_BT_TRACE("Sending Response....\n");
                gatt_status = wiced_bt_gatt_server_send_read_handle_rsp(conn_id, opcode,
                        to_send, from, NULL);
            }
        }
    }

    WICED_BT_TRACE("Returning read_handler: conn_id:0x%X hdl:0x%X offset:%u \n ",
            conn_id, p_data->handle, p_data->offset);
    return gatt_status;
}

/*******************************************************************************
* Function Name : bt_app_ans_gatts_req_write_handler
* *****************************************************************************
* Summary :
*    Process write request or write command from peer device
*
* Parameters:
*  conn_id       Connection ID
*  opcode        LE GATT request type opcode
*  p_data        Pointer to write request containing the data to write
*
* Return:
*  wiced_bt_gatt_status_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
******************************************************************************/
static wiced_bt_gatt_status_t bt_app_ans_gatts_req_write_handler(wiced_bt_gatt_opcode_t opcode,
        uint16_t conn_id,
        wiced_bt_gatt_write_req_t *p_data)
{
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_SUCCESS;
    WICED_BT_TRACE("Write_handler: conn_id:0x%X hdl:0x%X offset:%u len:%u \n ",
            conn_id, p_data->handle, p_data->offset, p_data->val_len);

    /* ANP server library takes care writing to ANS service characteristics */
    if ((HDLS_ANS <= p_data->handle) && (HDLC_ANS_ALERT_NOTIFICATION_CONTROL_POINT_VALUE >= p_data->handle))
    {
        gatt_status = wiced_bt_ans_process_gatt_write_req(conn_id, p_data);

        if (gatt_status == WICED_BT_GATT_SUCCESS)
        {
            gatt_status = wiced_bt_gatt_server_send_write_rsp(conn_id, opcode,
                    p_data->handle);
        }
        else
        {
            gatt_status = wiced_bt_gatt_server_send_error_rsp(conn_id, opcode,
                    p_data->handle, gatt_status);
        }
    }
    else
    {
        gatt_status = WICED_BT_GATT_INVALID_HANDLE;
    }

    return gatt_status;
}

/*******************************************************************************
* Function Name: bt_app_ans_gatts_req_callback
*******************************************************************************
* Summary:
*   Process GATT request from the peer. Even our main goal is to be a GATT client for the
*   ANCS service, we need to support mandatory GATT procedures.
*
* Parameters:
*  p_attr_req     Pointer to LE GATT connection status
*
* Return:
*  wiced_bt_gatt_status_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
*
******************************************************************************/
static wiced_bt_gatt_status_t bt_app_ans_gatts_req_callback(wiced_bt_gatt_attribute_request_t *p_attr_req)
{
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_ERROR;
    if (NULL != p_attr_req)
    {
        switch (p_attr_req->opcode)
        {
        case GATT_REQ_READ:
        case GATT_REQ_READ_BLOB:
            /* Attribute read request */
            gatt_status = bt_app_ans_gatts_req_read_handler(p_attr_req->opcode,
                    p_attr_req->conn_id,
                    &(p_attr_req->data.read_req),
                    p_attr_req->len_requested);
            break;

        case GATT_REQ_WRITE:
        case GATT_CMD_WRITE:
            /* Attribute write request */
            gatt_status = bt_app_ans_gatts_req_write_handler(p_attr_req->opcode,
                    p_attr_req->conn_id,
                    &(p_attr_req->data.write_req));
            break;

        case GATT_HANDLE_VALUE_NOTIF:
            WICED_BT_TRACE("GATT_HANDLE_VALUE_NOTIF received for Notification Sent \n");
            break;

        default:
            WICED_BT_TRACE("ERROR: Unhandled GATT_ATTRIBUTE_REQUEST_EVT Opcode: 0x%X\n",
                    p_attr_req->opcode);
            break;
        }
    }
    return gatt_status;
}

/*******************************************************************************
* Function Name: bt_app_ans_gatts_callback
*******************************************************************************
* Summary:
*   Callback for various GATT events.  As this application performs only as a
*   GATT server, some of the events are omitted.
*
* Parameters:
*   wiced_bt_gatt_evt_t event                : LE GATT event code of one
*                                              byte length
*   wiced_bt_gatt_event_data_t *p_event_data : Pointer to LE GATT event
*                                              structures
*
* Return:
*  wiced_bt_gatt_status_t: See possible status codes in wiced_bt_gatt_status_e
*  in wiced_bt_gatt.h
*
******************************************************************************/
static wiced_bt_gatt_status_t bt_app_ans_gatts_callback(wiced_bt_gatt_evt_t event,
        wiced_bt_gatt_event_data_t *p_data)
{
    wiced_bt_gatt_status_t result = WICED_BT_GATT_SUCCESS;

    if (NULL == p_data)
    {
        WICED_BT_TRACE("GATT Server Callback Event Data is pointing to NULL \n");
    }
    else
    {
        switch (event)
        {
            case GATT_CONNECTION_STATUS_EVT:
                if (p_data->connection_status.connected)
                {
                    bt_app_ans_connection_up(&p_data->connection_status);
                }
                else
                {
                    bt_app_ans_connection_down(&p_data->connection_status);
                }
                break;

            case GATT_ATTRIBUTE_REQUEST_EVT:
                result = bt_app_ans_gatts_req_callback(&p_data->attribute_request);
                break;

            default:
                result = WICED_BT_GATT_SUCCESS;
                break;
        }
    }

    return result;
}

/*******************************************************************************
* Function Name: ans_application_init
*******************************************************************************
* Summary:
*   This function handles application level initialization tasks and is called
*   from the BT management callback once the LE stack enabled event
*   (BTM_ENABLED_EVT) is triggered This function is executed in the
*   BTM_ENABLED_EVT management callback.
*
* Parameters:
*   None
*
* Return:
*  None
*
******************************************************************************/
void ans_application_init(void)
{
    wiced_bt_gatt_status_t gatt_status;
    wiced_result_t result;
    wiced_bt_ans_gatt_handles_t gatt_handles =
    {
            .new_alert =
            {
                    .supported_category = HDLC_ANS_SUPPORTED_NEW_ALERT_CATEGORY_VALUE,
                    .value = HDLC_ANS_NEW_ALERT_VALUE,
                    .configuration = HDLD_ANS_NEW_ALERT_CLIENT_CHAR_CONFIG,
            },
            .unread_alert =
            {
                    .supported_category = HDLC_ANS_SUPPORTED_UNREAD_ALERT_CATEGORY_VALUE,
                    .value = HDLC_ANS_UNREAD_ALERT_STATUS_VALUE,
                    .configuration = HDLD_ANS_UNREAD_ALERT_STATUS_CLIENT_CHAR_CONFIG,
            },
            .notification_control = HDLC_ANS_ALERT_NOTIFICATION_CONTROL_POINT_VALUE,
    };

    /* Initialize WICED BT ANS library */
    result = wiced_bt_ans_init(&gatt_handles);
    if (WICED_BT_SUCCESS != result)
        WICED_BT_TRACE("Err: wiced_bt_ans_init failed status:%d\n", result);

    /* Register with stack to receive GATT callback */
    gatt_status = wiced_bt_gatt_register(bt_app_ans_gatts_callback);

    WICED_BT_TRACE("wiced_bt_gatt_register: %d\n", gatt_status);

    /*  Tell stack to use our GATT databse */
    gatt_status = wiced_bt_gatt_db_init(gatt_database, gatt_database_len, NULL);

    WICED_BT_TRACE("wiced_bt_gatt_db_init %d\n", gatt_status);

    /* Allow peer to pair */
    wiced_bt_set_pairable_mode(true, false);

    WICED_BT_TRACE("Pairing allowed\n");

    /* Load the address resolution DB with the keys stored in the NVRAM */
    app_bt_add_devices_to_address_resolution_db();

    /* Currently application demonstrates,
     * simple alerts, email and SMS or MMS categories*/
    ans_app_cb.current_enabled_alert_cat = ANP_ALERT_CATEGORY_ENABLE_SIMPLE_ALERT |
            ANP_ALERT_CATEGORY_ENABLE_EMAIL |
            ANP_ALERT_CATEGORY_ENABLE_SMS_OR_MMS;

    /* Tell to ANS library on current supported categories */
    wiced_bt_ans_set_supported_new_alert_categories(DEFAULT_CONNECTION_ID,
            ans_app_cb.current_enabled_alert_cat);
    wiced_bt_ans_set_supported_unread_alert_categories(DEFAULT_CONNECTION_ID,
            ans_app_cb.current_enabled_alert_cat);

    /* Create UART Task for processing UART commands */
    if (pdPASS != xTaskCreate(uart_task, "uart_task", UART_TASK_STACK_SIZE,
            NULL, UART_TASK_PRIORITY, &uart_task_handle))
    {
        printf("Failed to create UART task!\n");
        handle_app_error();
    }

}

/* END OF FILE [] */
