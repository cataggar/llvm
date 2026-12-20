// RUN: %clang -target x86_64-unknown-uefi -S -emit-llvm -o - %s | \
// RUN:     FileCheck --check-prefix=X86_64_UEFI %s
// X86_64_UEFI: target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"

// RUN: %clang -target i386-unknown-uefi -S -emit-llvm -o - %s | \
// RUN:     FileCheck --check-prefix=I386_UEFI %s
// RUN: %clang -target i686-unknown-uefi -S -emit-llvm -o - %s | \
// RUN:     FileCheck --check-prefix=I386_UEFI %s
// I386_UEFI: target datalayout = "e-m:x-p:32:32-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32-a:0:32-S32"
