; RUN: llc -mtriple=i386-unknown-uefi -filetype=obj -o - %s | \
; RUN:   llvm-readobj --file-headers --symbols --relocations - | FileCheck %s
; RUN: llc -mtriple=i386-pc-windows-msvc -filetype=obj -o - %s | \
; RUN:   llvm-readobj --file-headers --symbols --relocations - | FileCheck %s
; RUN: llc -mtriple=i386-unknown-uefi-elf -filetype=obj -o - %s | \
; RUN:   llvm-readobj --file-headers - | FileCheck %s --check-prefix=ELF

; Verify i386-unknown-uefi emits a valid 32-bit PE/COFF object with x86 COFF
; symbol mangling (_), dllimport (__imp_), and extern_weak COFF stubs.

; CHECK: Format: COFF-i386
; CHECK: Arch: i386
; CHECK: Machine: IMAGE_FILE_MACHINE_I386 (0x14C)

; ELF: Format: elf32-i386
; ELF: Arch: i386
; ELF: Machine: EM_386 (0x3)

; CHECK: Relocations [
; CHECK:   Section ({{[0-9]+}}) .text {
; CHECK:     IMAGE_REL_I386_DIR32 __imp__imported_var
; CHECK:     IMAGE_REL_I386_DIR32 .refptr._weak_var
; CHECK:     IMAGE_REL_I386_REL32 _callee
; CHECK:   }
; CHECK:   Section ({{[0-9]+}}) .rdata$.refptr._weak_var {
; CHECK:     IMAGE_REL_I386_DIR32 _weak_var
; CHECK:   }
; CHECK: ]

; CHECK: Symbols [
; CHECK:   Name: .refptr._weak_var
; CHECK:   Name: @feat.00
; CHECK:   Name: _caller
; CHECK:   Name: __imp__imported_var
; CHECK:   Name: _callee
; CHECK:   Name: _weak_var
; CHECK: ]

@imported_var = external dllimport global i32
@weak_var = extern_weak global i32

declare i32 @callee(i32)

define i32 @caller() nounwind {
  %a = load i32, ptr @imported_var, align 4
  %b = ptrtoint ptr @weak_var to i32
  %c = add i32 %a, %b
  %r = call i32 @callee(i32 %c)
  ret i32 %r
}
