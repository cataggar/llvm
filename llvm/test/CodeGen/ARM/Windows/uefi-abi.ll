; RUN: llc -mtriple=thumbv7-unknown-uefi -mcpu=cortex-a9 -verify-machineinstrs -o - %s \
; RUN:   | FileCheck %s
; RUN: llc -mtriple=thumbv7-unknown-uefi -mcpu=cortex-a9 -filetype=obj -o - %s \
; RUN:   | llvm-readobj --file-headers --sections - | FileCheck %s --check-prefix=OBJ

; Verify 32-bit ARM UEFI ABI lowering:
; - va_start / va_copy use a single 32-bit pointer and AAPCS vararg homing,
; - extern_weak symbols and tail calls go through COFF .refptr. stubs,
; - division and FP<->i64 conversions use standard compiler-rt builtins (not
;   MSVC CRT __rt_*div* / __brkdiv0 / __stoi64 / __u64tod),
; - large stack + VLA with SEH uses r11 frame pointer and __chkstk.

; OBJ: Machine: IMAGE_FILE_MACHINE_ARMNT
; OBJ: Name: .text
; OBJ: Name: .xdata
; OBJ: Name: .pdata

@weak_var = extern_weak global i32
declare extern_weak void @weak_fn()
declare void @use_ptr(ptr)
declare void @llvm.va_start(ptr)
declare void @llvm.va_copy(ptr, ptr)

; CHECK-LABEL: test_va_copy:
; CHECK:       ldr [[VAL:r[0-9]+]], [r1]
; CHECK-NEXT:  str [[VAL]], [r0]
; CHECK-NEXT:  bx lr
define void @test_va_copy(ptr %dst, ptr %src) {
entry:
  call void @llvm.va_copy(ptr %dst, ptr %src)
  ret void
}

; CHECK-LABEL: test_va_start:
; CHECK:       sub sp, #12
; CHECK:       add [[AP:r[0-9]+]], sp, #{{[0-9]+}}
; CHECK:       str [[AP]], [{{.*}}]
define void @test_va_start(i32 %n, ...) {
entry:
  %ap = alloca ptr, align 4
  call void @llvm.va_start(ptr %ap)
  call void @use_ptr(ptr %ap)
  ret void
}

; CHECK-LABEL: test_extern_weak_var:
; CHECK:       movw r0, :lower16:.refptr.weak_var
; CHECK-NEXT:  movt r0, :upper16:.refptr.weak_var
; CHECK-NEXT:  ldr r0, [r0]
; CHECK-NEXT:  bx lr
define ptr @test_extern_weak_var() {
entry:
  ret ptr @weak_var
}

; CHECK-LABEL: test_extern_weak_tailcall:
; CHECK:       movw [[REG:r[0-9]+]], :lower16:.refptr.weak_fn
; CHECK-NEXT:  movt [[REG]], :upper16:.refptr.weak_fn
; CHECK-NEXT:  ldr [[REG]], {{\[}}[[REG]]{{\]}}
; CHECK-NEXT:  bx [[REG]]
define void @test_extern_weak_tailcall() {
entry:
  tail call void @weak_fn()
  ret void
}

; CHECK-LABEL: test_sdiv32:
; CHECK-NOT:   __rt_sdiv
; CHECK-NOT:   __brkdiv0
; CHECK:       b.w __divsi3
define i32 @test_sdiv32(i32 %a, i32 %b) {
entry:
  %q = sdiv i32 %a, %b
  ret i32 %q
}

; CHECK-LABEL: test_udiv64:
; CHECK-NOT:   __rt_udiv64
; CHECK-NOT:   __brkdiv0
; CHECK:       bl __udivdi3
define i64 @test_udiv64(i64 %a, i64 %b) {
entry:
  %q = udiv i64 %a, %b
  ret i64 %q
}

; CHECK-LABEL: test_fp_i64_casts:
; CHECK-NOT:   __stoi64
; CHECK-NOT:   __u64tod
; CHECK:       bl __fixsfdi
; CHECK:       bl __floatundidf
define double @test_fp_i64_casts(float %f) {
entry:
  %i = fptosi float %f to i64
  %d = uitofp i64 %i to double
  ret double %d
}

; CHECK-LABEL: test_large_frame_and_vla:
; CHECK:       .seh_proc test_large_frame_and_vla
; CHECK:       push.w {r11, lr}
; CHECK:       mov r11, sp
; CHECK:       bl __chkstk
; CHECK:       bl __chkstk
; CHECK:       .seh_endproc
define void @test_large_frame_and_vla(i32 %n) uwtable "frame-pointer"="all" {
entry:
  %fixed = alloca [4096 x i8], align 4
  %dyn = alloca i8, i32 %n, align 4
  call void @use_ptr(ptr %fixed)
  call void @use_ptr(ptr %dyn)
  ret void
}
