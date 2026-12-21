; RUN: llc -mtriple=msp430 < %s | FileCheck %s

; MSP430 has 2-byte stack alignment (S16) without dynamic stack realignment, so
; its data layout explicitly specifies i128:16. Verify that alloca i128 uses a
; 16-byte stack frame (not 30 bytes of over-alignment padding) and that
; variable shifts compute the stack address with add rather than bis (which
; would falsely assume 16-byte stack alignment).

; CHECK-LABEL: test_alloca:
; CHECK:       sub #16, r1
; CHECK:       add #16, r1
; CHECK-NEXT:  .cfi_def_cfa_offset 2
; CHECK-NEXT:  ret
define void @test_alloca() {
  %a = alloca i128
  store volatile i128 0, ptr %a
  ret void
}

; CHECK-LABEL: test_lshr:
; CHECK:       mov r1, r15
; CHECK-NEXT:  add #16, r15
; CHECK-NEXT:  add r14, r15
define i128 @test_lshr(i128 %a, i128 %b) {
  %r = lshr i128 %a, %b
  ret i128 %r
}
