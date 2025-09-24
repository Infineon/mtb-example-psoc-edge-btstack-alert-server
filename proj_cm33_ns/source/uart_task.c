/******************************************************************************
* File Name: uart_task.c
*
* Description: Implements the UART task for the Alert Notification Server (ANS),
*              handling input from the terminal to control alert settings and
*              notifications.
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

/*******************************************************************************
* Includes
******************************************************************************/
#include "cy_retarget_io.h"
#include "uart_task.h"
#include "bt_app_ans.h"

/*******************************************************************************
* Macros
******************************************************************************/
#define CHAR_BUFFER_LENGTH      (5U)
#define CHAR_NULL               '\0'
#define CHAR_CARRIAGE_RETURN    '\r'
#define CHAR_NEWLINE            '\n'
#define MAX_HEX_INPUT_RANGE     (0x3FFU)
#define MAX_INPUT_VALUE         (3U)
#define HEXADECIMAL_BASE        (16U)

/*******************************************************************************
* Global Variables
******************************************************************************/
/* Menu string for the Alert Notification Server application */
static const char bt_app_ans_app_menu[] = "\n\
================================== \n\
  Alert Notification Server Menu \n\
----------------------------------\n\
    1.  Set Supported New Alert Categories \n\
    2.  Set Supported Unread Alert Categories \n\
    3.  Scan and Connect \n\
    4.  Generate Alert \n\
    5.  Clear Alert \n\
    6.  Disconnect \n\
 =================================\n\
 Choose option (1-6): ";

/* String representing the alert IDs for selection */
static const char alert_ids[] = "\
    ----------------------------- \n\
    SIMPLE_ALERT          0 \n\
    EMAIL                 1 \n\
    NEWS                  2 \n\
    CALL                  3 \n\
    MISSED_CALL           4 \n\
    SMS_OR_MMS            5 \n\
    VOICE_MAIL            6 \n\
    SCHEDULE_ALERT        7 \n\
    HIGH_PRIORITY_ALERT   8 \n\
    INSTANT_MESSAGE       9 \n\
    ----------------------------- \n";

/* String representing bit positions for alert categories */
static const char alert_categ[] = "\n\
  Alert Categories Configurations\n\
--------------------------------------------- \n\
INSTANT_MESSAGE|HIGH_PRIORITY_ALERT|SCHEDULE_ALERT|VOICE_MAIL|SMS_OR_MMS|\
MISSED_CALL|CALL|NEWS|EMAIL|SIMPLE_ALERT\n\
       9       |        8          |       7      |    6     |    5     |\
      4    | 3  |  2 |  1  |   0 \n";

TaskHandle_t uart_task_handle;   /* Handle for the UART task */

/*******************************************************************************
* FUNCTION DEFINITIONS
******************************************************************************/
/******************************************************************************
* Function Name: uart_get_data()
*******************************************************************************
* Summary:
*         This function reads a single byte from the UART interface,
*         blocking until data is available.
*
* Parameters:
*          value : uart data
*
* Return:
*          None
*
******************************************************************************/
static void uart_get_data(uint8_t *value)
{
    uint32_t read_value = Cy_SCB_UART_Get(SCB2);
    while (CY_SCB_UART_RX_NO_DATA == read_value)
    {
        read_value = Cy_SCB_UART_Get(SCB2);
    }
    *value = (uint8_t)read_value;
}

/*******************************************************************************
* Function Name: read_hex_number
*******************************************************************************
* Summary:
*  Reads a hexadecimal number entered via UART terminal, terminating on "Enter".
*  It filters input for valid hexadecimal characters and converts the ASCII input
*  into a numerical value.
*
* Parameters:
*   unsigned int *hex_value : Pointer to store the hexadecimal number input
*
* Return:
*   cy_rslt_t
*
******************************************************************************/
cy_rslt_t read_hex_number(unsigned int *hex_value)
{
    int i=0;
    char input_buffer[CHAR_BUFFER_LENGTH];
    int input_index = 0;
    char *conversion_endptr;
    uint8_t read_character;
    cy_rslt_t result = CY_RSLT_SUCCESS;

    while(i < MAX_INPUT_VALUE)
    {
        uart_get_data(&read_character);

        if(CHAR_CARRIAGE_RETURN  == read_character)
        {
            break;
        }
        if ( (CHAR_NEWLINE != read_character) &&
                (CHAR_CARRIAGE_RETURN  != read_character) &&
                ((CHAR_BUFFER_LENGTH - 1) > input_index) )
        {
            if (isxdigit((unsigned char)read_character))
            {
                input_buffer[input_index++] = read_character;
            }
        }
        i++;
    }

    input_buffer[input_index] = CHAR_NULL;

    /* Convert the hexadecimal string to a numerical value */
    *hex_value = (uint16_t)strtol(input_buffer, &conversion_endptr, HEXADECIMAL_BASE);

    if ( (CHAR_NULL != *conversion_endptr) ||
            (MAX_HEX_INPUT_RANGE < *hex_value) )
    {
        printf("Invalid input: out of range (0 to 0x3FF)\n");
        result = -1;
    }

    return result;
}

/*******************************************************************************
* Function Name: uart_task
*******************************************************************************
* Summary:
*  Task that processes input received via UART and executes commands related to
*  the Alert Notification Server. It interacts with the user through a command
*  menu displayed in the terminal.
*
* Parameters:
* void *pvParameters:  Not used
*
* Return:
* None
*
******************************************************************************/
void uart_task(void *pvParameters)
{
    wiced_bt_gatt_status_t status = WICED_BT_SUCCESS;
    unsigned int alert_id = 0;
    unsigned int alert_category = 0;
    uint8_t uart_response;

    for (;;)
    {
        printf("%s\n", bt_app_ans_app_menu);
        uart_get_data(&uart_response);
        switch (uart_response)
        {
            case '1': /* Set Supported New Alert Categories */
                printf("\nSetting New Alert Categories supported on the Server\n");
                printf("%s", alert_categ);
                printf("Each bit represents one category.\n For example,"
                        " '3FF' (0b1111111111) enables all new alert categories.\n");
                printf("Enter hex number:\n");

                if(CY_RSLT_SUCCESS != read_hex_number(&alert_category))
                {
                    printf("Error: Failed to read the new alert category input.\n");
                    continue;
                }
                else
                {
                    printf("Entered New Alert Categories: 0x%X\n", alert_category);
                }
                status = bt_app_ans_handle_set_supported_new_alert_categories(
                        (uint16_t)alert_category, LEN_2_BYTE);
                if (status == WICED_BT_SUCCESS)
                {
                    printf("Setting New Alert Categories in Server successful.\n");
                }
                break;

            case '2': /* Set Supported Unread Alert Categories */
                printf("\nSetting Unread Alert Categories supported on the Server\n");
                printf("%s", alert_categ);
                printf("Each bit represents one category.\n For example,"
                        " '3FF' (0b1111111111) enables all unread alert categories.\n");
                printf("Enter hex number:\n");

                if(CY_RSLT_SUCCESS != read_hex_number(&alert_category))
                {
                    printf("Error: Failed to read the unread alert category input.\n");
                    continue;
                }
                else
                {
                    printf("Entered Unread Alert Categories: 0x%X\n",
                            alert_category);
                }
                status = bt_app_ans_handle_set_supported_unread_alert_categories
                        ((uint16_t)alert_category, LEN_2_BYTE);
                if (status == WICED_BT_SUCCESS)
                {
                    printf("Setting Unread Alert Categories in Server successful.\n");
                }
                break;

            case '3': /* Scan and Connect */
                status = bt_app_ans_start_scan_connect();
                if (status == WICED_BT_SUCCESS)
                {
                    printf("Scan and Connect Initiated. \n");
                }
                else
                {
                    printf("Failed to initiate Scan and Connect.\n");
                }
                break;

            case '4': /* Generate Alert */
                printf("\n    Alert Categories \n");
                printf("%s", alert_ids);
                printf("Enter Category ID (0-9) and Press 'Enter' to generate an Alert:\n");

                if(CY_RSLT_SUCCESS != read_hex_number(&alert_id))
                {
                    printf("Error: Failed to read the input.\n");
                    continue;
                }
                else
                {
                    printf("Generating alert for Category ID: 0x%X\n", alert_id);
                }
                status = bt_app_ans_handle_generate_alert((uint8_t)alert_id, LEN_1_BYTE);
                if (status == WICED_BT_SUCCESS)
                {
                    printf("Successfully generated an alert for Category ID 0x%X.\n", alert_id);
                }
                else
                {
                    printf("Failed to generate an alert for Category ID 0x%X.\n", alert_id);
                }
                break;

            case '5': /* Clear Alert */
                printf("\n    Alert Categories \n");
                printf("%s", alert_ids);
                printf("Enter Category ID (0-9) and Press 'Enter' to clear an Alert:\n");

                if(CY_RSLT_SUCCESS != read_hex_number(&alert_id))
                {
                    printf("Error: Failed to read the input.\n");
                    continue;
                }
                else
                {
                    printf("Clearing alert for Category ID: 0x%X\n", alert_id);
                }
                status = bt_app_ans_handle_clear_alert((uint8_t)alert_id, LEN_1_BYTE);
                if (status == WICED_BT_SUCCESS)
                {
                    printf("Successfully cleared the alert for Category ID 0x%X.\n", alert_id);
                }
                else
                {
                    printf("Failed to clear the alert for Category ID 0x%X.\n", alert_id);
                }
                break;

            case '6': /* Disconnect */
                status = bt_app_ans_disconnect();
                if (status == WICED_BT_SUCCESS)
                {
                    printf("Disconnect initiated. \n");
                }
                break;

            default:
            printf("Unknown ANS Command. Select a valid option from the menu.\n");
            break;
        }

        if (status != WICED_BT_SUCCESS)
        {
            printf("\n Command Failed. Status: 0x%X \n", status);
            status = WICED_BT_SUCCESS;
        }
    }
}

/* END OF FILE [] */
