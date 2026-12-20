; RUN: split-file %s %t
; RUN: not llc -mtriple=wasm32-unknown-unknown -mattr=-multivalue < %t/def-pair.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc -mtriple=wasm64-unknown-unknown -mattr=-multivalue < %t/def-pair.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc -mtriple=wasm32-unknown-unknown -mattr=-multivalue -O0 < %t/def-single.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc -mtriple=wasm32-unknown-unknown -mattr=-multivalue < %t/call-direct.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc -mtriple=wasm64-unknown-unknown -mattr=-multivalue -O0 < %t/call-indirect.ll -o /dev/null 2>&1 | FileCheck %s

; Using the wasm_multivalue calling convention without +multivalue must emit a
; compiler error rather than silently falling back to sret.

; CHECK: error:
; CHECK-SAME: WebAssembly 'wasm_multivalue' calling convention requires the 'multivalue' target feature

;--- def-pair.ll
%pair = type { i32, i32 }

define wasm_multivalue %pair @returns_pair_mv() {
  ret %pair { i32 1, i32 2 }
}

;--- def-single.ll
define wasm_multivalue i32 @returns_i32_mv(i32 %x) {
  ret i32 %x
}

;--- call-direct.ll
%pair = type { i32, i32 }

declare wasm_multivalue %pair @ext_mv()

define void @caller() {
  %p = call wasm_multivalue %pair @ext_mv()
  ret void
}

;--- call-indirect.ll
%pair = type { i32, i32 }

define void @caller_indirect(ptr %fn) {
  %p = call wasm_multivalue %pair %fn()
  ret void
}
