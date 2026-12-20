// REQUIRES: x86-registered-target
// RUN: %clang_cc1 -triple i386-unknown-uefi -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple i386-unknown-uefi -S -o - %s | FileCheck %s --check-prefix=ASM

// i386-unknown-uefi does not support TLS, so C++ local static initialization
// must use the non-TLS bitfield guard instead of thread_local _Init_thread_epoch.

// CHECK-NOT: thread_local
// CHECK-NOT: _Init_thread_epoch
// CHECK-NOT: _Init_thread_header
// CHECK-DAG: @"?$S1@?1??f@@YAHXZ@4IA" = internal global i32 0, align 4
// CHECK-LABEL: define dso_local noundef i32 @"?f@@YAHXZ"()
// CHECK: load i32, ptr @"?$S1@?1??f@@YAHXZ@4IA"
// CHECK: and i32 {{.*}}, 1
// CHECK: call noundef i32 @"?make@@YAHXZ"()

// ASM-LABEL: "?f@@YAHXZ":
// ASM: "?$S1@?1??f@@YAHXZ@4IA"
// ASM: calll "?make@@YAHXZ"
// ASM: retl

int make();
int f() {
  static int a = make();
  return a;
}
