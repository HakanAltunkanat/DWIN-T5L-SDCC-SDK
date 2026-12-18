/* T5L SDCC register declarations. See register_review.md for evidence and limits. */
#ifndef DWIN_T5L_SDCC_REGS_H
#define DWIN_T5L_SDCC_REGS_H
#ifndef __SDCC_mcs51
#error This header requires SDCC targeting mcs51
#endif
/* Addresses preserved from the supplied Keil header, except IEN3 added from guide. */
__sfr __at (0x80) P0;
__sfr __at (0x81) SP;
__sfr __at (0x82) DPL;
__sfr __at (0x83) DPH;
__sfr __at (0x87) PCON;
__sfr __at (0x88) TCON;
__sfr __at (0x89) TMOD;
__sfr __at (0x8C) TH0;
__sfr __at (0x8A) TL0;
__sfr __at (0x8D) TH1;
__sfr __at (0x8B) TL1;
__sfr __at (0x8E) CKCON;
__sfr __at (0x90) P1;
__sfr __at (0x93) DPC;
__sfr __at (0x94) PAGESEL;
__sfr __at (0x95) D_PAGESEL;
__sfr __at (0x98) SCON0;
__sfr __at (0x99) SBUF0;
__sfr __at (0xBA) SREL0H;
__sfr __at (0xAA) SREL0L;
__sfr __at (0x9B) SCON1;
__sfr __at (0x9C) SBUF1;
__sfr __at (0xBB) SREL1H;
__sfr __at (0x9D) SREL1L;
__sfr __at (0x9A) IEN2;
__sfr __at (0xA0) P2;
__sfr __at (0xA8) IEN0;
__sfr __at (0xA9) IP0;
__sfr __at (0xB0) P3;
__sfr __at (0xB8) IEN1;
__sfr __at (0xB9) IP1;
/* Sample-only definition: not independently located in the reviewed ASIC tables. */
__sfr __at (0xBF) IRCON2;
/* Sample-only definition: not independently located in the reviewed ASIC tables. */
__sfr __at (0xC0) IRCON;
__sfr __at (0xC8) T2CON;
__sfr __at (0xCB) TRL2H;
__sfr __at (0xCA) TRL2L;
__sfr __at (0xCD) TH2;
__sfr __at (0xCC) TL2;
__sfr __at (0xD0) PSW;
__sfr __at (0xD8) ADCON;
__sfr __at (0xE0) ACC;
__sfr __at (0xF0) B;
__sfr __at (0xF8) RAMMODE;
__sfr __at (0xF1) ADR_H;
__sfr __at (0xF2) ADR_M;
__sfr __at (0xF3) ADR_L;
__sfr __at (0xF4) ADR_INC;
__sfr __at (0xFA) DATA3;
__sfr __at (0xFB) DATA2;
__sfr __at (0xFC) DATA1;
__sfr __at (0xFD) DATA0;
__sfr __at (0x96) SCON2T;
__sfr __at (0x97) SCON2R;
__sfr __at (0xD9) BODE2_DIV_H;
/* UNRESOLVED: sample=0xE7, ASIC guide p29=0xD7. No default address. */
#ifdef DWIN_BODE2_DIV_L_ADDRESS
#if DWIN_BODE2_DIV_L_ADDRESS != 0xE7 && DWIN_BODE2_DIV_L_ADDRESS != 0xD7
#error DWIN_BODE2_DIV_L_ADDRESS must be 0xE7 or 0xD7
#endif
__sfr __at (DWIN_BODE2_DIV_L_ADDRESS) BODE2_DIV_L;
#endif
__sfr __at (0x9E) SBUF2_TX;
__sfr __at (0x9F) SBUF2_RX;
__sfr __at (0xA7) SCON3T;
__sfr __at (0xAB) SCON3R;
__sfr __at (0xAE) BODE3_DIV_H;
__sfr __at (0xAF) BODE3_DIV_L;
__sfr __at (0xAC) SBUF3_TX;
__sfr __at (0xAD) SBUF3_RX;
__sfr __at (0x8F) CAN_CR;
__sfr __at (0x91) CAN_IR;
__sfr __at (0xE8) CAN_ET;
__sfr __at (0xB7) P0MDOUT;
__sfr __at (0xBC) P1MDOUT;
__sfr __at (0xBD) P2MDOUT;
__sfr __at (0xBE) P3MDOUT;
__sfr __at (0xC9) MUX_SEL;
__sfr __at (0xF9) PORTDRV;
__sfr __at (0xE5) MAC_MODE;
__sfr __at (0xE6) DIV_MODE;
__sfr __at (0xFE) EXADR;
__sfr __at (0xFF) EXDATA;
/* ASIC guide p33: absent from supplied header; required initial value is zero. */
__sfr __at (0xD1) IEN3;
/* Bit addresses calculated from the supplied SFR base + bit index. */
__sbit __at (0x8F) TF1;
__sbit __at (0x8E) TR1;
__sbit __at (0x8D) TF0;
__sbit __at (0x8C) TR0;
__sbit __at (0x8B) IE1;
__sbit __at (0x8A) IT1;
__sbit __at (0x89) IE0;
__sbit __at (0x88) IT0;
__sbit __at (0x99) TI0;
__sbit __at (0x98) RI0;
__sbit __at (0xAF) EA;
__sbit __at (0xAD) ET2;
__sbit __at (0xAC) ES0;
__sbit __at (0xAB) ET1;
__sbit __at (0xAA) EX1;
__sbit __at (0xA9) ET0;
__sbit __at (0xA8) EX0;
__sbit __at (0xBD) ES3R;
__sbit __at (0xBC) ES3T;
__sbit __at (0xBB) ES2R;
__sbit __at (0xBA) ES2T;
__sbit __at (0xB9) ECAN;
__sbit __at (0xB3) RTC_SDA;
__sbit __at (0xB2) RTC_SCL;
__sbit __at (0xC6) TF2;
__sbit __at (0xC8) TR2;
__sbit __at (0xD7) CY;
__sbit __at (0xD6) AC;
__sbit __at (0xD5) F0;
__sbit __at (0xD4) RS1;
__sbit __at (0xD3) RS0;
__sbit __at (0xD2) OV;
__sbit __at (0xD1) F1;
__sbit __at (0xD0) P;
__sbit __at (0xFF) APP_REQ;
__sbit __at (0xFE) APP_EN;
__sbit __at (0xFD) APP_RW;
__sbit __at (0xFC) APP_ACK;
__sbit __at (0x80) TR4;
__sbit __at (0x81) TR5;
/* Naming aliases only; they do not write registers. */
#define CKON CKCON
#define DAGESEL PAGESEL
#define MAC_CN MAC_MODE
#define DIV_CN DIV_MODE
/* DPC decrement encoding follows the ASIC guide, not the sample comment. */
#define DWIN_DPC_FIXED 0x00u
#define DWIN_DPC_INCREMENT 0x01u
#define DWIN_DPC_DECREMENT 0x03u
#endif

