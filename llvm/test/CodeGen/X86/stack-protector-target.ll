; Test target-specific stack cookie location.
; RUN: llc -mtriple=i386-linux < %s -o - | FileCheck --check-prefix=I386-TLS %s
; RUN: llc -mtriple=x86_64-linux < %s -o - | FileCheck --check-prefix=X64-TLS %s

; RUN: llc -mtriple=i386-linux-android < %s -o - | FileCheck --check-prefix=I386-TLS %s
; RUN: llc -mtriple=x86_64-linux-android < %s -o - | FileCheck --check-prefix=X64-TLS %s

; RUN: llc -mtriple=i386-kfreebsd < %s -o - | FileCheck --check-prefix=I386-TLS %s
; RUN: llc -mtriple=x86_64-kfreebsd < %s -o - | FileCheck --check-prefix=X64-TLS %s

; RUN: llc -mtriple=x86_64-unknown-linux-gnux32 -verify-machineinstrs < %s -o - | FileCheck --check-prefix=X32-TLS %s
; RUN: llc -mtriple=x86_64-unknown-linux-muslx32 -verify-machineinstrs < %s -o - | FileCheck --check-prefix=X32-TLS %s
; RUN: llc -mtriple=x86_64-unknown-linux-x32 -verify-machineinstrs < %s -o - | FileCheck --check-prefix=X32-GLOBAL %s

define void @_Z1fv() sspreq {
entry:
  %x = alloca i32, align 4
  call void @_Z7CapturePi(ptr nonnull %x)
  ret void
}

declare void @_Z7CapturePi(ptr)

; X64-TLS: movq %fs:40, %[[B:.*]]
; X64-TLS: movq %[[B]], 16(%rsp)
; X64-TLS: movq %fs:40, %[[C:.*]]
; X64-TLS: cmpq 16(%rsp), %[[C]]

; I386-TLS: movl %gs:20, %[[B:.*]]
; I386-TLS: movl %[[B]], 8(%esp)
; I386-TLS: movl %gs:20, %[[C:.*]]
; I386-TLS: cmpl 8(%esp), %[[C]]

; X32-TLS: movl %fs:40, %[[B:.*]]
; X32-TLS: movl %[[B]], {{[0-9]+}}(%esp)
; X32-TLS: movl %fs:40, %[[C:.*]]
; X32-TLS: cmpl {{[0-9]+}}(%esp), %[[C]]

; X32-GLOBAL: movl __stack_chk_guard(%rip), %[[B:.*]]
; X32-GLOBAL: movl %[[B]], {{[0-9]+}}(%esp)
; X32-GLOBAL: movl __stack_chk_guard(%rip), %[[C:.*]]
; X32-GLOBAL: cmpl {{[0-9]+}}(%esp), %[[C]]
