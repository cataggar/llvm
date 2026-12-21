; RUN: llc -mtriple=lanai < %s | FileCheck %s

; Lanai has an 8-byte stack alignment (S64) without dynamic stack realignment,
; so its data layout explicitly specifies i128:64. Verify that i128 allocas and
; variable shifts do not assume 16-byte stack alignment (which would fold
; +8/+12 address arithmetic into bitwise `or`).

; CHECK-LABEL: test_alloca:
; CHECK-NOT:   or %r{{[0-9]+}}, 0x8,
; CHECK-NOT:   or %r{{[0-9]+}}, 0xc,
; CHECK:       st %r0, -12[%fp]
; CHECK:       st %r0, -16[%fp]
; CHECK:       st %r0, -24[%fp]
define void @test_alloca() {
  %a = alloca i128
  store volatile i128 0, ptr %a
  ret void
}

; CHECK-LABEL: test_lshr:
; CHECK-NOT:   or %r{{[0-9]+}}, 0x8,
; CHECK-NOT:   or %r{{[0-9]+}}, 0xc,
define i128 @test_lshr(i128 %a, i128 %b) {
  %r = lshr i128 %a, %b
  ret i128 %r
}
