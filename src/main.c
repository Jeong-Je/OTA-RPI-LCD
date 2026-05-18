#include <stdio.h>
#include <unistd.h>
#include <wiringPi.h>

#include "monitor.h"
#include "lcd_i2c_driver.h"
#include "state.h"

#define BTN_LEFT   17
#define BTN_RIGHT  27
#define BTN_ENTER  22

typedef enum
{
    MENU_YES,
    MENU_NO

} MENU_STATE;

/* ========================= */
/* GLOBAL */
/* ========================= */

STATE current_state = STATE_IDLE;
STATE prev_state    = -1;

MENU_STATE current_menu = MENU_YES;
MENU_STATE prev_menu    = -1;

int current_progress = 0;
int prev_progress    = -1;

char ecu_name[16]    = "MOTOR";
char ecu_version[16] = "1.2";

/* ========================= */
/* 화면 렌더 */
/* ========================= */

void render_screen()
{
    switch (current_state)
    {
        case STATE_IDLE:

            lcd_idle_screen();

            break;

        case STATE_UPDATE_PENDING:
            lcd_ready_screen();
            break;

        case STATE_UPDATE_AVAILABLE:

            lcd_update_screen(
                ecu_name,
                ecu_version,
                current_menu == MENU_YES
            );

            break;

        case STATE_DOWNLOADING:

            lcd_downloading_screen(
                current_progress
            );

            break;

        case STATE_VERIFYING:

            lcd_verify_screen();

            break;

        case STATE_SUCCESS:

            lcd_success_screen();

            break;

        case STATE_FAILED:

            lcd_fail_screen();

            break;

        default:
            break;
    }
}

/* ========================= */
/* OTA TEST */
/* ========================= */

void start_ota_test()
{
    current_state = STATE_DOWNLOADING;

    for (int i = 0; i <= 100; i += 10)
    {
        current_progress = i;

        usleep(500000);

        if (prev_progress != current_progress)
        {
            render_screen();

            prev_progress = current_progress;
        }
    }

    current_state = STATE_VERIFYING;

    render_screen();

    sleep(2);

    current_state = STATE_SUCCESS;

    render_screen();

    sleep(3);

    current_state = STATE_IDLE;
}

/* ========================= */
/* BUTTON ISR */
/* ========================= */

void left_button_interrupt()
{
    if (current_state != STATE_UPDATE_AVAILABLE)
        return;

    current_menu = MENU_YES;
}

void right_button_interrupt()
{
    if (current_state != STATE_UPDATE_AVAILABLE)
        return;

    current_menu = MENU_NO;
}

void enter_button_interrupt()
{
    if (current_state == STATE_UPDATE_PENDING)
    {
        current_state = STATE_UPDATE_AVAILABLE;

        return;
    }

    if (current_state != STATE_UPDATE_AVAILABLE)
        return;

    if (current_menu == MENU_YES)
    {
        start_ota_test();
    }
    else
    {
        current_state = STATE_UPDATE_PENDING;
    }
}

/* ========================= */
/* MAIN */
/* ========================= */

int main()
{
    lcd_driver_init();

    wiringPiSetupGpio();

    /* INPUT */
    pinMode(BTN_LEFT, INPUT);
    pinMode(BTN_RIGHT, INPUT);
    pinMode(BTN_ENTER, INPUT);

    /* INTERNAL PULL-UP */
    pullUpDnControl(BTN_LEFT, PUD_UP);
    pullUpDnControl(BTN_RIGHT, PUD_UP);
    pullUpDnControl(BTN_ENTER, PUD_UP);

    /* INTERRUPT */
    wiringPiISR(
        BTN_LEFT,
        INT_EDGE_FALLING,
        &left_button_interrupt
    );

    wiringPiISR(
        BTN_RIGHT,
        INT_EDGE_FALLING,
        &right_button_interrupt
    );

    wiringPiISR(
        BTN_ENTER,
        INT_EDGE_FALLING,
        &enter_button_interrupt
    );

    /* 초기 화면 */
    current_state = STATE_IDLE;
    render_screen();

    while (1)
    {
        /* 테스트용 */
        static int once = 0;

        if (!once)
        {
            sleep(3);

            current_state = STATE_UPDATE_AVAILABLE;

            once = 1;
        }

        /* 상태 변경 감지 */
        if (prev_state    != current_state ||
            prev_menu     != current_menu)
        {
            render_screen();

            prev_state = current_state;
            prev_menu  = current_menu;
        }

        usleep(300000);
    }

    return 0;
}