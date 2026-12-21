; RUN: llc -mtriple=avr -mcpu=atmega328 < %s | FileCheck %s

; AVR aligns all scalar types to 1 byte (i64:8), so its data layout explicitly
; specifies i128:8. Verify that {i8, i128} occupies 17 bytes on the stack with
; no dynamic 16-byte stack realignment.

; CHECK-LABEL: test_alloca:
; CHECK:       sbiw r28, 17
; CHECK-NOT:   andi r{{[0-9]+}}, 240
; CHECK:       adiw r28, 17
define void @test_alloca() {
  %a = alloca { i8, i128 }
  store volatile i8 1, ptr %a
  ret void
}
