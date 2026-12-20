; RUN: split-file %s %t
; RUN: not --crash llc < %t/eh-pair.ll -exception-model=emscripten -mattr=+multivalue 2>&1 | FileCheck %s --check-prefix=ERR
; RUN: not --crash llc < %t/eh-i128.ll -exception-model=emscripten -mattr=+multivalue 2>&1 | FileCheck %s --check-prefix=ERR
; RUN: not --crash llc < %t/eh-v1i128.ll -exception-model=emscripten -mattr=+multivalue 2>&1 | FileCheck %s --check-prefix=ERR
; RUN: not --crash llc < %t/eh-v2i32.ll -exception-model=emscripten -mattr=+multivalue,-simd128 2>&1 | FileCheck %s --check-prefix=ERR
; RUN: not --crash llc < %t/sjlj-pair.ll -enable-emscripten-sjlj -mattr=+multivalue 2>&1 | FileCheck %s --check-prefix=ERR
; RUN: llc < %t/eh-single.ll -exception-model=emscripten -mattr=+multivalue,-simd128 | FileCheck %s --check-prefix=SINGLE
; RUN: llc < %t/eh-v1.ll -exception-model=emscripten -mattr=+multivalue,-simd128 | FileCheck %s --check-prefix=V1-NOSIMD
; RUN: llc < %t/eh-v1.ll -exception-model=emscripten -mattr=+multivalue,+simd128 | FileCheck %s --check-prefix=V1-SIMD
; RUN: llc < %t/eh-v2i32.ll -exception-model=emscripten -mattr=+multivalue,+simd128 | FileCheck %s --check-prefix=V2-SIMD

; Emscripten EH / SjLj does not support multivalue returns on wasm_multivalue
; callees, while single-Wasm-value wasm_multivalue invokes (including <1 x i32>,
; <1 x double>, and <=128-bit vectors with +simd128) continue to work.

; ERR: LLVM ERROR: Emscripten EH/SjLj does not support multivalue returns

;--- eh-pair.ll
target triple = "wasm32-unknown-unknown"

declare wasm_multivalue { i32, i32 } @foo(i32)
declare i32 @__gxx_personality_v0(...)
declare ptr @__cxa_begin_catch(ptr)
declare void @__cxa_end_catch()

define void @exception() personality ptr @__gxx_personality_v0 {
entry:
  invoke wasm_multivalue { i32, i32 } @foo(i32 3)
          to label %try.cont unwind label %lpad

lpad:
  %1 = landingpad { ptr, i32 }
          catch ptr null
  %2 = extractvalue { ptr, i32 } %1, 0
  %3 = call ptr @__cxa_begin_catch(ptr %2)
  call void @__cxa_end_catch()
  br label %try.cont

try.cont:
  ret void
}

;--- eh-i128.ll
target triple = "wasm32-unknown-unknown"

declare wasm_multivalue i128 @foo_i128(i32)
declare i32 @__gxx_personality_v0(...)
declare ptr @__cxa_begin_catch(ptr)
declare void @__cxa_end_catch()

define void @exception_i128() personality ptr @__gxx_personality_v0 {
entry:
  invoke wasm_multivalue i128 @foo_i128(i32 3)
          to label %try.cont unwind label %lpad

lpad:
  %1 = landingpad { ptr, i32 }
          catch ptr null
  %2 = extractvalue { ptr, i32 } %1, 0
  %3 = call ptr @__cxa_begin_catch(ptr %2)
  call void @__cxa_end_catch()
  br label %try.cont

try.cont:
  ret void
}

;--- eh-v1i128.ll
target triple = "wasm32-unknown-unknown"

declare wasm_multivalue <1 x i128> @foo_v1i128(i32)
declare i32 @__gxx_personality_v0(...)
declare ptr @__cxa_begin_catch(ptr)
declare void @__cxa_end_catch()

define void @exception_v1i128() personality ptr @__gxx_personality_v0 {
entry:
  invoke wasm_multivalue <1 x i128> @foo_v1i128(i32 3)
          to label %try.cont unwind label %lpad

lpad:
  %1 = landingpad { ptr, i32 }
          catch ptr null
  %2 = extractvalue { ptr, i32 } %1, 0
  %3 = call ptr @__cxa_begin_catch(ptr %2)
  call void @__cxa_end_catch()
  br label %try.cont

try.cont:
  ret void
}

;--- eh-v2i32.ll
target triple = "wasm32-unknown-unknown"

declare wasm_multivalue <2 x i32> @foo_v2i32(i32)
declare i32 @__gxx_personality_v0(...)
declare ptr @__cxa_begin_catch(ptr)
declare void @__cxa_end_catch()

; V2-SIMD-LABEL: exception_v2i32:
; V2-SIMD: call invoke_Vi
define <2 x i32> @exception_v2i32() personality ptr @__gxx_personality_v0 {
entry:
  %r = invoke wasm_multivalue <2 x i32> @foo_v2i32(i32 3)
          to label %try.cont unwind label %lpad

lpad:
  %1 = landingpad { ptr, i32 }
          catch ptr null
  %2 = extractvalue { ptr, i32 } %1, 0
  %3 = call ptr @__cxa_begin_catch(ptr %2)
  call void @__cxa_end_catch()
  ret <2 x i32> zeroinitializer

try.cont:
  ret <2 x i32> %r
}

;--- sjlj-pair.ll
target triple = "wasm32-unknown-unknown"

%struct.__jmp_buf_tag = type { [6 x i32], i32, [32 x i32] }

declare wasm_multivalue { i32, i32 } @foo(i32)
; Function Attrs: returns_twice
declare i32 @setjmp(ptr) #0
; Function Attrs: noreturn
declare void @longjmp(ptr, i32) #1
declare ptr @malloc(i32)
declare void @free(ptr)

define void @setjmp_longjmp() {
entry:
  %buf = alloca [1 x %struct.__jmp_buf_tag], align 16
  %call = call i32 @setjmp(ptr %buf) #0
  call wasm_multivalue { i32, i32 } @foo(i32 3)
  call void @longjmp(ptr %buf, i32 1) #1
  unreachable
}

attributes #0 = { returns_twice }
attributes #1 = { noreturn }

;--- eh-single.ll
target triple = "wasm32-unknown-unknown"

declare wasm_multivalue i32 @foo_i32(i32)
declare i32 @__gxx_personality_v0(...)
declare ptr @__cxa_begin_catch(ptr)
declare void @__cxa_end_catch()

; SINGLE-LABEL: exception_single:
; SINGLE: call invoke_ii
define i32 @exception_single() personality ptr @__gxx_personality_v0 {
entry:
  %r = invoke wasm_multivalue i32 @foo_i32(i32 3)
          to label %try.cont unwind label %lpad

lpad:
  %1 = landingpad { ptr, i32 }
          catch ptr null
  %2 = extractvalue { ptr, i32 } %1, 0
  %3 = call ptr @__cxa_begin_catch(ptr %2)
  call void @__cxa_end_catch()
  ret i32 0

try.cont:
  ret i32 %r
}

;--- eh-v1.ll
target triple = "wasm32-unknown-unknown"

declare wasm_multivalue <1 x i32> @foo_v1i32(i32)
declare wasm_multivalue <1 x double> @foo_v1f64(i32)
declare i32 @__gxx_personality_v0(...)
declare ptr @__cxa_begin_catch(ptr)
declare void @__cxa_end_catch()

; V1-NOSIMD-LABEL: exception_v1i32:
; V1-NOSIMD: call invoke_ii
; V1-SIMD-LABEL: exception_v1i32:
; V1-SIMD: call invoke_Vi
define <1 x i32> @exception_v1i32() personality ptr @__gxx_personality_v0 {
entry:
  %r = invoke wasm_multivalue <1 x i32> @foo_v1i32(i32 3)
          to label %try.cont unwind label %lpad

lpad:
  %1 = landingpad { ptr, i32 }
          catch ptr null
  %2 = extractvalue { ptr, i32 } %1, 0
  %3 = call ptr @__cxa_begin_catch(ptr %2)
  call void @__cxa_end_catch()
  ret <1 x i32> zeroinitializer

try.cont:
  ret <1 x i32> %r
}

; V1-NOSIMD-LABEL: exception_v1f64:
; V1-NOSIMD: call invoke_di
; V1-SIMD-LABEL: exception_v1f64:
; V1-SIMD: call invoke_Vi
define <1 x double> @exception_v1f64() personality ptr @__gxx_personality_v0 {
entry:
  %r = invoke wasm_multivalue <1 x double> @foo_v1f64(i32 3)
          to label %try.cont unwind label %lpad

lpad:
  %1 = landingpad { ptr, i32 }
          catch ptr null
  %2 = extractvalue { ptr, i32 } %1, 0
  %3 = call ptr @__cxa_begin_catch(ptr %2)
  call void @__cxa_end_catch()
  ret <1 x double> zeroinitializer

try.cont:
  ret <1 x double> %r
}
