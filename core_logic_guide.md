# Core Logic Guide for PIC10F200 (12-bit Baseline Core) Implementation

## 1. Opcode Filtering in `src/pic14/pcode.h` and `gen.c`

The 12-bit core lacks several instructions present in the 14-bit core. The following macros in `PIC_OPCODE` must be treated carefully. If the compiler attempts to emit them for a 12-bit target, we must emit an error or a workaround.

**Missing Opcodes:**
*   `ADDLW`
*   `SUBLW`
*   `RETURN` (Use `RETLW 0`)
*   `RETFIE`
*   `ADDWFC` / `SUBWFB` (Enhanced core only, already handled)

**Action:**
*   In `gen.c`, within the code generation functions, check `pic14_getPIC()->is12BitCore`.
*   If true, avoid emitting the missing opcodes.

## 2. Arithmetic Workarounds (The "Missing ADDLW/SUBLW" Problem)

### A. Implementing `W = W + k` (ADDLW k)

Since `ADDLW` is missing, we cannot directly add a literal to W.
**Strategy:** Use a temporary register (`_temp`) if available, or force allocation of a temp.
*   **Step 1:** `MOVWF _temp` (Save W)
*   **Step 2:** `MOVLW k` (Load literal)
*   **Step 3:** `ADDWF _temp, 0` (Add temp to W, result in W)

**Implementation in `genarith.c` (`genAddLit`):**
```c
if (pic14_getPIC()->is12BitCore) {
    // Cannot use ADDLW
    // alloc temp reg?
    // fallback:
    emitpcode(POC_MOVWF, popGet(tempReg, 0));
    emitpcode(POC_MOVLW, popGetLit(lit));
    emitpcode(POC_ADDWF, popGet(tempReg, 0)); // dest=W
} else {
    emitpcode(POC_ADDLW, popGetLit(lit));
}
```

### B. Implementing `W = k - W` (SUBLW k)

`SUBLW k` calculates `W = k - W`.
**Strategy:**
*   `W = k - W` is equivalent to `W = k + (~W) + 1`.
*   Step 1: `XORLW 0xFF` (W = ~W)
*   Step 2: `MOVWF _temp`
*   Step 3: `MOVLW k`
*   Step 4: `ADDWF _temp, 0` (W = k + ~W)
*   Step 5: How to add +1 without ADDLW?
    *   We can't easily.
    *   Alternative: `SUBWF f, d` does `d = f - W`.
    *   If we put `k` in `f`:
        *   `MOVLW k`
        *   `MOVWF _temp`
        *   (Restore original W? No, W was the subtrahend)
        *   Wait, `SUBLW k` subtracts W *from* k.
        *   If we save W to `_temp2`, load `k` to `_temp1`... too expensive.
    *   **Better Strategy:**
        *   We need `result = k - W`.
        *   Save W to `_temp`.
        *   Load `k` to W.
        *   `SUBWF _temp, 0` -> `W = _temp - W` = `W_orig - k`. WRONG.
        *   `SUBWF` is `f - W`.
        *   If `f` holds `k`, and `W` holds `W_orig`: `k - W_orig`.
        *   Sequence:
            1.  `MOVWF _temp` (save W_orig, we assume we need it later? No, W is input)
            2.  `MOVWF _temp_W`
            3.  `MOVLW k`
            4.  `MOVWF _temp_k`
            5.  `MOVF _temp_W, 0` (W = W_orig)
            6.  `SUBWF _temp_k, 0` (W = _temp_k - W = k - W_orig).
    *   **Optimization (Use 1 temp):**
        *   We start with W.
        *   We want `k - W`.
        *   Store W to `_temp`.
        *   Load `k` to W.
        *   `SUBWF _temp, 0` -> `_temp - W` = `W_orig - k`. Still backwards.
    *   **Correct Logic:** `k - W`.
        *   `k + (~W) + 1`.
        *   `XORLW 0xFF`. (W = ~W)
        *   `ADDLW 1`. (Problematic)
        *   `ADDLW k`. (Problematic)
    *   **Alternative:**
        *   Use `SUBWF`.
        *   Load `k` into `_temp`.
        *   `SUBWF _temp, 0`. (W = `_temp` - W = `k` - W).
        *   THIS IS IT.
        *   Steps:
            1.  `MOVWF _temp_W` (Save W)
            2.  `MOVLW k`
            3.  `MOVWF _temp_k`
            4.  `MOVF _temp_W, 0` (Restore W)
            5.  `SUBWF _temp_k, 0` (W = k - W).
        *   Wait, we can avoid saving W if we can load `k` into `_temp` without destroying W? No, `MOVLW` destroys W.
        *   So we MUST save W.
        *   Steps:
            1.  `MOVWF _save_W`
            2.  `MOVLW k`
            3.  `MOVWF _k_reg`
            4.  `MOVF _save_W, 0`
            5.  `SUBWF _k_reg, 0`
        *   Requires 2 bytes of temp RAM? Or 1 if we define `_k_reg` as a constant? No, `SUBWF` needs a file register.
        *   Actually, if `k` is a literal, we can't use it in `SUBWF` directly.
        *   **Refined Workaround:**
            *   Requires 1 reserved temp byte (`_reserved_sub`).
            *   `MOVWF _reserved_save` (Save W)
            *   `MOVLW k`
            *   `MOVWF _reserved_sub` (Store k)
            *   `MOVF _reserved_save, 0` (Restore W)
            *   `SUBWF _reserved_sub, 0` (W = k - W)
            *   Requires 2 temp bytes? Can we do it with 1?
            *   `W` is input.
            *   `W = k - W`.
            *   `~W + 1 + k`.
            *   `XORLW 0xFF` (W = ~W).
            *   If we can `ADDLW (k+1)`, we are good.
            *   But we can't `ADDLW`.
            *   See Strategy A for `ADDLW`.
            *   `ADDLW (k+1)` -> `MOVWF _temp`, `MOVLW (k+1)`, `ADDWF _temp, 0`.
            *   Total sequence for `SUBLW k`:
                1. `XORLW 0xFF`
                2. `MOVWF _temp`
                3. `MOVLW (k+1)`
                4. `ADDWF _temp, 0`
            *   This works! And only uses 1 temp byte.

## 3. Variable Storage & Stack

*   **Constraint:** No hardware stack pointer manipulation.
*   **Constraint:** 16 bytes RAM.
*   **Action:**
    *   Disable `stack-auto`.
    *   Force `static` allocation for all locals (`--no-overlay` might not be enough, might need overlay *with* static).
    *   Actually, "Static Overlay" means we overlay variables but statically allocate their addresses at compile time. SDCC's `mcs51` model does this.
    *   For PIC10, we likely want to map the "stack" to a static block if recursion is disabled.
    *   Update `main.c`: `options.stackAuto = 0`.
    *   Ensure `src/pic14/ralloc.c` does not try to allocate spill locations on a stack.

## 4. Return Instructions

*   `RETURN` opcode is missing.
*   `RETLW k` opcode exists.
*   **Workaround:** Replace `RETURN` with `RETLW 0`. The value in W will be 0, but if the function returns void, it doesn't matter. If it returns a value (in W), `RETLW 0` clobbers it.
*   **Critical:** Functions returning a value in W must NOT use `RETLW 0` if they computed the result in W.
*   But `RETLW k` *loads* W with k and returns.
*   If we want to return the current W:
    *   We can't use `RETLW`.
    *   We don't have `RETURN`.
    *   This is a known limitation of Baseline cores.
    *   **Solution:** The calling convention must account for this.
    *   Or, we store the result in a global `_return_val`, and the caller reads it?
    *   Actually, 12-bit core limitations say "W is destroyed on return" if using `RETLW`.
    *   Wait, is `RETURN` truly missing?
    *   Datasheet Table 9-2: `RETLW k` is the *only* return instruction.
    *   This implies we *cannot* return a calculated value in W unless it is a literal `k`.
    *   **Implication:** Functions cannot return `char` in W in the standard way.
    *   **SDCC Strategy:**
        *   Pass return values in a static memory location (global register), not W.
        *   Or, inline functions.
        *   Or, accept that `return x;` where x is computed is expensive.
        *   SDCC uses `W` for 8-bit returns.
        *   We must change the ABI for PIC12 to return 8-bit values in a register (e.g., `_return_byte`).

## 5. Summary of `gen.c` Changes

*   **`genReturn`**: Emit `RETLW 0` instead of `RETURN`. Warn if returning value in W.
*   **`genAddLit`**: Implement `ADDLW` workaround (using temp).
*   **`genMinus`**: Implement `SUBLW` workaround (using temp + XOR).
*   **Register Allocator**: Ensure no assumptions about `FSR` as stack pointer.
