; demo.asm: computes 5! = 120, leaving the result in R1
; Starts at x8200, where the simulator begins, and stops at x80FF.

.OS
.CODE
.ADDR x80FF
HALT                    ; the simulator stops when PC reaches x80FF

.ADDR x8200
  CONST R0, #5          ; A = 5
  ADD R1, R0, #0        ; B = A

LOOP
  CMPI R0, #1           ; compare A with 1
  BRnz DONE             ; if A <= 1, finish
  ADD R0, R0, #-1       ; A = A - 1
  MUL R1, R1, R0        ; B = B * A
  BRnzp LOOP

DONE
  JMP HALT              ; R1 = 120 (x0078)
