#include "sdcc/dwin_sdk.h"

/**
 * @brief Initialize the board and DGUS/RTC services, then continuously service the SDK. Never returns.
 */
void main(void)
{
    t5l_board_init();
    dwin_services_init(DWIN_SERVICE_DGUS|DWIN_SERVICE_RTC);

    while (1)
    {
        dwin_poll();
    }
}
