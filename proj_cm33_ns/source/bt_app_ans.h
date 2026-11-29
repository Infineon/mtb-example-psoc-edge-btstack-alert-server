/******************************************************************************
* File Name: bt_app_ans.h
*
* Description: Header file for bt_app_ans.c
*
* Related Document: See README.md
*
*******************************************************************************
* (c) 2024-2026, Infineon Technologies AG, or an affiliate of Infineon
* Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is
* owned by Infineon Technologies AG or one of its affiliates ("Infineon")
* and is protected by and subject to worldwide patent protection, worldwide
* copyright laws, and international treaty provisions. Therefore, you may use
* this Software only as provided in the license agreement accompanying the
* software package from which you obtained this Software. If no license
* agreement applies, then any use, reproduction, modification, translation, or
* compilation of this Software is prohibited without the express written
* permission of Infineon.
*
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
* INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
* THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
* SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
* Infineon reserves the right to make changes to the Software without notice.
* You are responsible for properly designing, programming, and testing the
* functionality and safety of your intended application of the Software, as
* well as complying with any legal requirements related to its use. Infineon
* does not guarantee that the Software will be free from intrusion, data theft
* or loss, or other breaches ("Security Breaches"), and Infineon shall have
* no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any
* application where a failure of the Product or any consequences of the use
* thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

#ifndef _BT_APP_ANS_H_
#define _BT_APP_ANS_H_

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include <stdint.h>
#include "cycfg_gatt_db.h"
#include "cycfg_bt_settings.h"
#include "cycfg_gap.h"
#include "wiced_memory.h"
#include "wiced_bt_stack.h"
#include "wiced_bt_dev.h"
#include "wiced_bt_ble.h"
#include "wiced_bt_gatt.h"
#include "wiced_bt_cfg.h"
#include "wiced_bt_uuid.h"
#include "wiced_bt_trace.h"
#include "wiced_bt_stack_platform.h"
#include "app_bt_bonding.h"
#include "app_bt_utils.h"
#include "uart_task.h"
#include "COMPONENT_ans/wiced_bt_anp.h"
#include "COMPONENT_ans/wiced_bt_ans.h"
#include "COMPONENT_ans/wiced_bt_gatt_util.h"

/*******************************************************************************
 * Macros
 *******************************************************************************/
#define LEN_1_BYTE (1U)
#define LEN_2_BYTE (2U)
#define LOCAL_BDA_LEN (6U)

/* Enable below block for verbose logging via printf */
#define ENABLE_BT_VERBOSE_LOGS                  (0)

#if ENABLE_BT_VERBOSE_LOGS
#ifdef WICED_BT_TRACE
#undef WICED_BT_TRACE
#endif
#define WICED_BT_TRACE                      printf
#endif

/*******************************************************************************
 *                    STRUCTURES AND ENUMERATIONS
 *******************************************************************************/
typedef struct
{
    uint16_t conn_id;
    wiced_bt_anp_alert_category_enable_t current_enabled_alert_cat;
} bt_app_ans_cb_t; /* Application control block */

/******************************************************************************
* Extern Variables
*****************************************************************************/
extern wiced_bt_heap_t *p_default_heap;
extern uint8_t ans_bd_address[];

/******************************************************************************
* Function Declarations
******************************************************************************/
wiced_result_t bt_app_ans_management_callback(wiced_bt_management_evt_t event,
        wiced_bt_management_evt_data_t *p_event_data);
uint16_t bt_app_ans_handle_set_supported_new_alert_categories(uint16_t p_data, uint8_t length);
uint16_t bt_app_ans_handle_set_supported_unread_alert_categories(uint16_t p_data, uint8_t length);
uint16_t bt_app_ans_handle_generate_alert(uint8_t p_data, uint8_t len);
uint16_t bt_app_ans_handle_clear_alert(uint8_t p_data, uint8_t len);
uint16_t bt_app_ans_start_scan_connect(void);
uint16_t bt_app_ans_disconnect(void);
void ans_application_init(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _BT_APP_ANS_H_ */
