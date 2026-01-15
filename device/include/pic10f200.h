#ifndef __PIC10F200_H__
#define __PIC10F200_H__

/*
 * Header file for the Microchip PIC10F200
 */

/*
 * Register definitions
 */

#define INDF_ADDR       0x000
#define TMR0_ADDR       0x001
#define PCL_ADDR        0x002
#define STATUS_ADDR     0x003
#define FSR_ADDR        0x004
#define OSCCAL_ADDR     0x005
#define GPIO_ADDR       0x006
#define CMCON0_ADDR     0x007

/*
 * STATUS Register bits
 */
#define GPWUF_BIT       7
#define TO_BIT          4
#define PD_BIT          3
#define Z_BIT           2
#define DC_BIT          1
#define C_BIT           0

/*
 * OSCCAL Register bits
 */
#define CAL6_BIT        7
#define CAL5_BIT        6
#define CAL4_BIT        5
#define CAL3_BIT        4
#define CAL2_BIT        3
#define CAL1_BIT        2
#define CAL0_BIT        1
#define FOSC4_BIT       0

/*
 * CMCON0 Register bits (PIC10F204/206 only, but harmless here if unused)
 */
#define CMPOUT_BIT      7
#define COUTEN_BIT      6
#define POL_BIT         5
#define CMPT0CS_BIT     4
#define CMPON_BIT       3
#define CNREF_BIT       2
#define CPTREF_BIT      1
#define CWU_BIT         0

/*
 * Register Definitions
 */

extern __sfr  __at(INDF_ADDR)     INDF;
extern __sfr  __at(TMR0_ADDR)     TMR0;
extern __sfr  __at(PCL_ADDR)      PCL;
extern __sfr  __at(STATUS_ADDR)   STATUS;
extern __sfr  __at(FSR_ADDR)      FSR;
extern __sfr  __at(OSCCAL_ADDR)   OSCCAL;
extern __sfr  __at(GPIO_ADDR)     GPIO;
extern __sfr  __at(CMCON0_ADDR)   CMCON0;

/*
 * Bit Definitions
 */

/* STATUS bits */
extern __sbit __at(STATUS_ADDR * 8 + GPWUF_BIT) GPWUF;
extern __sbit __at(STATUS_ADDR * 8 + TO_BIT)    TO;
extern __sbit __at(STATUS_ADDR * 8 + PD_BIT)    PD;
extern __sbit __at(STATUS_ADDR * 8 + Z_BIT)     Z;
extern __sbit __at(STATUS_ADDR * 8 + DC_BIT)    DC;
extern __sbit __at(STATUS_ADDR * 8 + C_BIT)     C;

/* GPIO bits */
extern __sbit __at(GPIO_ADDR * 8 + 3) GP3;
extern __sbit __at(GPIO_ADDR * 8 + 2) GP2;
extern __sbit __at(GPIO_ADDR * 8 + 1) GP1;
extern __sbit __at(GPIO_ADDR * 8 + 0) GP0;

/* OSCCAL bits */
extern __sbit __at(OSCCAL_ADDR * 8 + CAL6_BIT) CAL6;
extern __sbit __at(OSCCAL_ADDR * 8 + CAL5_BIT) CAL5;
extern __sbit __at(OSCCAL_ADDR * 8 + CAL4_BIT) CAL4;
extern __sbit __at(OSCCAL_ADDR * 8 + CAL3_BIT) CAL3;
extern __sbit __at(OSCCAL_ADDR * 8 + CAL2_BIT) CAL2;
extern __sbit __at(OSCCAL_ADDR * 8 + CAL1_BIT) CAL1;
extern __sbit __at(OSCCAL_ADDR * 8 + CAL0_BIT) CAL0;
extern __sbit __at(OSCCAL_ADDR * 8 + FOSC4_BIT) FOSC4;

/* CMCON0 bits */
extern __sbit __at(CMCON0_ADDR * 8 + CMPOUT_BIT)  CMPOUT;
extern __sbit __at(CMCON0_ADDR * 8 + COUTEN_BIT)  COUTEN;
extern __sbit __at(CMCON0_ADDR * 8 + POL_BIT)     POL;
extern __sbit __at(CMCON0_ADDR * 8 + CMPT0CS_BIT) CMPT0CS;
extern __sbit __at(CMCON0_ADDR * 8 + CMPON_BIT)   CMPON;
extern __sbit __at(CMCON0_ADDR * 8 + CNREF_BIT)   CNREF;
extern __sbit __at(CMCON0_ADDR * 8 + CPTREF_BIT)  CPTREF;
extern __sbit __at(CMCON0_ADDR * 8 + CWU_BIT)     CWU;

/*
 * Instructions
 */
#define TRIS_GPIO() __asm tris 6 __endasm
#define OPTION_REG() __asm option __endasm

/*
 * Configuration Bits
 */
// _MCLRE_ON:  1xxx
// _MCLRE_OFF: 0xxx
// _CP_ON:     x0xx
// _CP_OFF:    x1xx
// _WDT_ON:    xx1x
// _WDT_OFF:   xx0x
//
// These are usually handled by the __config macro in the C source or assembler.
// For SDCC, we can define macros to help constructs the config word.

#define _MCLRE_ON  0x0010
#define _MCLRE_OFF 0x0000
#define _CP_ON     0x0000
#define _CP_OFF    0x0008
#define _WDT_ON    0x0004
#define _WDT_OFF   0x0000

#endif
