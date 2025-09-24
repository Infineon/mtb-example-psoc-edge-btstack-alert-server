/******************************************************************************
* File Name: bt_app_ans.h
*
* Description: Header file for bt_app_ans.c
*
* Related Document: See README.md
*
*******************************************************************************
* Copyright 2024-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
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
