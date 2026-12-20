; RUN: llc -mtriple=i386-unknown-uefi -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=i386-pc-windows-msvc -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=i386-unknown-uefi -verify-machineinstrs -filetype=obj -o - %s | \
; RUN:   llvm-readobj --sections --codeview - | FileCheck %s --check-prefix=OBJ

declare void @callee(ptr)

; CHECK-LABEL: _fpo_func:
; CHECK: .cv_fpo_proc _fpo_func 4
; CHECK: .cv_fpo_pushreg %esi
; CHECK: .cv_fpo_stackalloc 32
; CHECK: .cv_fpo_endprologue
; CHECK: .cv_fpo_endproc
; CHECK: .cv_fpo_data _fpo_func

; OBJ: Name: .debug$S
; OBJ: Subsection [
; OBJ:   SubSectionType: FrameData (0xF5)

define i32 @fpo_func(i32 %x) nounwind !dbg !4 {
  %buf = alloca [32 x i8], align 4
  call void @callee(ptr %buf), !dbg !7
  %y = add i32 %x, 1, !dbg !7
  ret i32 %y, !dbg !7
}

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2, !3}
!0 = distinct !DICompileUnit(language: DW_LANG_C99, file: !1, isOptimized: false, runtimeVersion: 0, emissionKind: FullDebug)
!1 = !DIFile(filename: "fpo.c", directory: ".")
!2 = !{i32 2, !"CodeView", i32 1}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "fpo_func", scope: !1, file: !1, line: 1, type: !5, spFlags: DISPFlagDefinition, unit: !0)
!5 = !DISubroutineType(types: !6)
!6 = !{null}
!7 = !DILocation(line: 2, scope: !4)
