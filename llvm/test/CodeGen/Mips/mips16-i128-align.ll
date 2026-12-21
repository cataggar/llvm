; RUN: llc -mtriple=mipsel-linux-gnu -mattr=+mips16 < %s | FileCheck %s --check-prefix=MIPS16-LE
; RUN: llc -mtriple=mips-linux-gnu -mattr=+mips16 < %s | FileCheck %s --check-prefix=MIPS16-BE

; MIPS16 does not support dynamic stack realignment (StackRealignable=false),
; so temporary stack slots must be clamped to the 8-byte O32 stack alignment
; rather than emitting bitwise `or` on 16-byte-assumed frame pointers, and
; over-aligned static allocas must dynamically align $sp.

; MIPS16-LE-LABEL: test_lshr:
; MIPS16-LE:       addiu $2, $sp, 0
; MIPS16-LE-NEXT:  addu $5, $2, $3
; MIPS16-BE-LABEL: test_lshr:
; MIPS16-BE:       addiu $2, $sp, 0
; MIPS16-BE-NEXT:  addiu $2, 16
define i128 @test_lshr(i128 %a, i128 %b) {
  %r = lshr i128 %a, %b
  ret i128 %r
}

; MIPS16-LE-LABEL: test_alloca:
; MIPS16-LE:       addiu $2, -16
; MIPS16-LE:       and $3, $2
; MIPS16-LE:       move $sp, $3
; MIPS16-BE-LABEL: test_alloca:
; MIPS16-BE:       addiu $2, -16
; MIPS16-BE:       and $3, $2
; MIPS16-BE:       move $sp, $3
define void @test_alloca() {
  %a = alloca i128
  store volatile i128 0, ptr %a
  ret void
}
