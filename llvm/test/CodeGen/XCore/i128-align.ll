; RUN: llc -mtriple=xcore < %s | FileCheck %s

; XCore has a 4-byte stack alignment and does not support dynamic stack
; realignment, so its data layout explicitly specifies i128:32. Verify that
; wide variable shifts and i128 allocas compile without hitting
; "emitPrologue unsupported alignment".

; CHECK-LABEL: test_lshr:
; CHECK:       entsp
; CHECK:       retsp
define i128 @test_lshr(i128 %a, i128 %b) {
  %r = lshr i128 %a, %b
  ret i128 %r
}

; CHECK-LABEL: test_alloca:
; CHECK:       entsp 4
; CHECK:       retsp 4
define void @test_alloca(ptr %p) {
  %a = alloca i128
  store volatile i128 0, ptr %a
  %v = load volatile i128, ptr %a
  store i128 %v, ptr %p
  ret void
}
