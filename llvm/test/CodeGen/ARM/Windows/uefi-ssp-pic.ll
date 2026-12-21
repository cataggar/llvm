; RUN: llc -mtriple=thumbv7-unknown-uefi -relocation-model=pic -verify-machineinstrs -o - %s \
; RUN:   | FileCheck %s --check-prefix=ASM
; RUN: llc -mtriple=thumbv7-unknown-uefi -relocation-model=pic -filetype=obj -o - %s \
; RUN:   | llvm-readobj -r - | FileCheck %s --check-prefix=RELOC
; RUN: llc -mtriple=thumbv7-unknown-uefi -relocation-model=static -filetype=obj -o - %s \
; RUN:   | llvm-readobj -r - | FileCheck %s --check-prefix=RELOC

; ARM COFF has no PC-relative MOV32T relocation, so expanding LOAD_STACK_GUARD
; under PIC must still use t2MOVi32imm (IMAGE_REL_ARM_MOV32T), not t2MOV_ga_pcrel.

; ASM-LABEL: ssp_func:
; ASM:       movw [[R0:r[0-9]+]], :lower16:__stack_chk_guard
; ASM-NEXT:  movt [[R0]], :upper16:__stack_chk_guard
; ASM:       ldr [[R1:r[0-9]+]], {{\[}}[[R0]]{{\]}}
; ASM:       bl use_buf
; ASM:       movw [[R2:r[0-9]+]], :lower16:__stack_chk_guard
; ASM-NEXT:  movt [[R2]], :upper16:__stack_chk_guard
; ASM:       bl __stack_chk_fail

; RELOC: IMAGE_REL_ARM_MOV32T __stack_chk_guard
; RELOC: IMAGE_REL_ARM_MOV32T __stack_chk_guard

declare dso_local void @use_buf(ptr)

define dso_local void @ssp_func() sspstrong {
entry:
  %buf = alloca [16 x i8], align 4
  call void @use_buf(ptr nonnull %buf)
  ret void
}
