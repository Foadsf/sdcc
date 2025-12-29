#include "pcode.h"
#include "gen.h"

/*
 * Workaround for missing ADDLW instruction on 12-bit Baseline Core.
 * Logic: W = W + val
 * 1. MOVWF _STACK_0
 * 2. MOVLW val
 * 3. ADDWF _STACK_0, W (result in W)
 */
void genAddLit12(int val)
{
    pCodeOp *tempReg;
    val &= 0xFF;

    if (val == 0) return;

    /* Optimization: +1 -> MOVWF temp, INCF temp, W */
    if (val == 1) {
        tempReg = newpCodeOpRegFromStr("_STACK_0");
        emitpcode(POC_MOVWF, tempReg);
        emitpcode(POC_INCFW, tempReg);
        return;
    }

    /* Optimization: -1 (255) -> MOVWF temp, DECF temp, W */
    if (val == 0xFF) {
        tempReg = newpCodeOpRegFromStr("_STACK_0");
        emitpcode(POC_MOVWF, tempReg);
        emitpcode(POC_DECFW, tempReg);
        return;
    }

    /* General Case: MOVWF temp, MOVLW val, ADDWF temp, W */
    tempReg = newpCodeOpRegFromStr("_STACK_0");
    emitpcode(POC_MOVWF, tempReg);
    emitpcode(POC_MOVLW, popGetLit(val));
    emitpcode(POC_ADDWF, tempReg); // Add File (temp) to W, result in W
}

/*
 * Workaround for W = W - k (Standard Subtraction)
 * W = W + (-k)
 */
void genSubLit12(int val)
{
    genAddLit12(-val);
}

/*
 * Workaround for missing SUBLW k (W = k - W)
 * Used in comparisons.
 * Logic: W = k - W
 * W = k + (~W) + 1
 */
void genSubLW12(int val)
{
    // 1. W = ~W
    emitpcode(POC_XORLW, popGetLit(0xFF));
    // 2. W = W + k + 1
    genAddLit12(val + 1);
}
