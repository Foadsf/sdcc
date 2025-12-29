#if defined(_10F200) || defined(_10F204)
  #include <pic10f200.h>
#elif defined(_10F202) || defined(_10F206)
  #include <pic10f206.h>
#else
  #error "Unknown Target"
#endif

// Configuration Word is at 0xFFF for all 10F2xx devices.
#define CONFIG_ADDR 0xFFF

// Disable WDT, MCLR, Code Protect.
// _MCLRE_OFF = 0 (Bit 4=0) for 10F200.
// _CP_OFF    = 8 (Bit 3=1)
// _WDT_OFF   = 0 (Bit 2=0)
// Total: 0x008.
__code unsigned int __at(CONFIG_ADDR) __config = _MCLRE_OFF | _CP_OFF | _WDT_OFF;

void delay(unsigned char n) {
    while(n--) {
        unsigned char i = 0;
        // Simple loop delay
        while(i < 50) i++;
    }
}

void main(void) {
    volatile unsigned char count = 0;

    // 1. OSCCAL calibration
    // The startup code *should* handle this.

    // 2. Configure I/O
    // We want GP0 output.
    // TRIS 6 instruction.
    // 0 = Output, 1 = Input.
    // 0b1110 = 0xE.
    __asm
        movlw 0x0E
        tris 6
    __endasm;

    // 3. Device Specific Logic
#if defined(_10F206) || defined(_10F204)
    // Initialize Comparator
    // CMCON0: CMPOUT(7) ... CMPON(3).
    // Set CMPON = 1 (Bit 3) to enable for test.
    CMCON0 = 0x08; // CMPON=1 (Bit 3 set)
#endif

    // 4. Main Loop
    while(1) {
#if defined(_10F206)
        // On 206, read comparator output (CMPOUT bit 7 of CMCON0)
        if (CMCON0 & 0x80) {
            GPIO = 1;
        } else {
            GPIO = 0;
        }
#else
        // Test Logic for 200/202:
        // 1. Comparison (Logic > 5) -> Triggers Subtraction Logic
        count++;
        if (count > 5) {
            GPIO = 1; // High
            count = 0; // Reset
        } else {
            GPIO = 0; // Low
        }
        delay(100);
#endif
    }
}
