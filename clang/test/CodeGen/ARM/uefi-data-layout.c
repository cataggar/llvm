// RUN: %clang -target thumbv7-unknown-uefi -S -emit-llvm -o - %s | \
// RUN:     FileCheck --check-prefix=ARM_UEFI %s
// RUN: %clang -target armv7-unknown-uefi -S -emit-llvm -o - %s | \
// RUN:     FileCheck --check-prefix=ARM_UEFI %s
// ARM_UEFI: target datalayout = "e-m:w-p:32:32-Fi8-i64:64-v128:64:128-a:0:32-n32-S64"
