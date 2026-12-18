#ifndef DWIN_CONFIG_H
#define DWIN_CONFIG_H
#define DWIN_CPU_HZ 206438400UL
#ifndef DWIN_UART3_CRC
#define DWIN_UART3_CRC 0
#endif
#ifndef DWIN_UART4_CRC
#define DWIN_UART4_CRC 0
#endif
#ifndef DWIN_UART5_CRC
#define DWIN_UART5_CRC 0
#endif
#ifndef DWIN_UART3_ACK
#define DWIN_UART3_ACK 0
#endif
#ifndef DWIN_UART4_ACK
#define DWIN_UART4_ACK 1
#endif
#ifndef DWIN_UART5_ACK
#define DWIN_UART5_ACK 1
#endif
#ifndef DWIN_UART3_UPLOAD
#define DWIN_UART3_UPLOAD 1
#endif
#ifndef DWIN_UART4_UPLOAD
#define DWIN_UART4_UPLOAD 1
#endif
#ifndef DWIN_UART5_UPLOAD
#define DWIN_UART5_UPLOAD 1
#endif
/* Preserve the supplied working Keil profile (E7). ASIC guide p29 says
 * D7 instead. Keep the alternative explicit; do not silently change the
 * reference hardware mapping during a compiler/SDK port. */
#ifndef DWIN_BODE2_DIV_L_ADDRESS
#define DWIN_BODE2_DIV_L_ADDRESS 0xE7
#endif
#define DWIN_OK 0u
#define DWIN_E_ARGUMENT 16u
#define DWIN_E_RANGE 17u
#define DWIN_E_TIMEOUT 18u
#define DWIN_E_DISABLED 19u
#define DWIN_E_BUSY 20u
#define DWIN_E_DIV_ZERO 21u
#endif

