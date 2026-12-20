; RUN: llc -filetype=obj -mtriple=wasm32-unknown-unknown < %s | llvm-dwarfdump - | FileCheck %s

; CHECK: DW_TAG_pointer_type
; CHECK-NEXT: DW_AT_type ({{.*}} "void () __attribute__((wasm_multivalue))")
; CHECK: DW_TAG_subroutine_type
; CHECK: DW_AT_calling_convention (DW_CC_LLVM_WasmMultivalue)

define wasm_multivalue void @foo() !dbg !4 {
  ret void, !dbg !9
}

@fp = global ptr @foo, align 4, !dbg !10

!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2, !3}

!0 = distinct !DICompileUnit(language: DW_LANG_C99, file: !1, isOptimized: false, runtimeVersion: 0, emissionKind: FullDebug, globals: !11)
!1 = !DIFile(filename: "test.c", directory: "/")
!2 = !{i32 7, !"Dwarf Version", i32 4}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "foo", scope: !1, file: !1, line: 1, type: !5, scopeLine: 1, spFlags: DISPFlagDefinition, unit: !0)
!5 = !DISubroutineType(cc: DW_CC_LLVM_WasmMultivalue, types: !6)
!6 = !{null}
!7 = !DIDerivedType(tag: DW_TAG_pointer_type, baseType: !5, size: 32)
!9 = !DILocation(line: 1, column: 1, scope: !4)
!10 = !DIGlobalVariableExpression(var: !12, expr: !DIExpression())
!11 = !{!10}
!12 = distinct !DIGlobalVariable(name: "fp", scope: !0, file: !1, line: 2, type: !7, isLocal: false, isDefinition: true)
