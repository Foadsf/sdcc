#include "pcode.h"
#include "gen.h"

/*
 * Workaround for missing ADDLW instruction on 12-bit Baseline Core.
 *
 * Algorithm to implement W = W + val:
 * 1. Store W (which holds the old value) into a temp register.
 * 2. Load the literal 'val' into W.
 * 3. Add the temp register to W.
 *
 * Since we don't have ADDLW, we must perform the addition via a file register.
 * ADDWF f, d -> Add W and f. Result in W (d=0) or f (d=1).
 *
 * Sequence:
 *   MOVWF _STACK_0   ; Save W_old to temp
 *   MOVLW val        ; Load literal to W
 *   ADDWF _STACK_0,0 ; W = _STACK_0 + W = W_old + val
 *
 * Note: _STACK_0 must be a reserved scratchpad register defined in the
 * device memory map.
 */
void genAddLit12bit(int val)
{
    pCodeOp *tempReg;

    /* Get reference to the scratchpad register _STACK_0 */
    /* Assuming popRegFromString can look it up or we create a direct op */
    tempReg = newpCodeOpRegFromStr("_STACK_0");

    val &= 0xFF; // Ensure 8-bit

    /* Optimization: val == 0 */
    if (val == 0) {
        return;
    }

    /* Optimization: val == 1 -> INCF W, F is invalid.
     * INCF f, d. We can't target W directly as 'f'.
     * But we can do: MOVWF temp, INCF temp, W.
     * Costs: 2 cycles.
     * General algo: MOVWF temp, MOVLW 1, ADDWF temp, W. Costs: 3 cycles.
     * So specialized INCF sequence is better.
     */
    if (val == 1) {
        emitpcode(POC_MOVWF, tempReg);
        emitpcode(POC_INCFW, tempReg); // Result in W
        return;
    }

    /* Optimization: val == -1 (255) -> DECF */
    if (val == 0xFF) {
        emitpcode(POC_MOVWF, tempReg);
        emitpcode(POC_DECFW, tempReg); // Result in W
        return;
    }

    /* General Case */
    emitpcode(POC_MOVWF, tempReg);
    emitpcode(POC_MOVLW, popGetLit(val));
    emitpcode(POC_ADDWF, tempReg); // Result in W (implicit d=0)
}
