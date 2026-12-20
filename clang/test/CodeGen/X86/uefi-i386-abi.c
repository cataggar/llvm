// RUN: %clang_cc1 -triple i386-unknown-uefi -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple i386-pc-windows-msvc -emit-llvm -o - %s | FileCheck %s

// i386-unknown-uefi follows the 32-bit Windows MSVC ABI: ILP32 types, 8-byte
// double/long long alignment, 64-bit IEEE double long double, char* va_list,
// leading "_" user label prefix, and Win32 struct passing/return conventions.

#include <stdarg.h>

// CHECK: target datalayout = "e-m:x-p:32:32-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32-a:0:32-S32"

// CHECK: @sizeof_long = dso_local global i32 4
// CHECK: @sizeof_ptr = dso_local global i32 4
// CHECK: @sizeof_wchar = dso_local global i32 2
// CHECK: @sizeof_long_double = dso_local global i32 8
// CHECK: @sizeof_va_list = dso_local global i32 4
// CHECK: @alignof_double = dso_local global i32 8
// CHECK: @alignof_long_long = dso_local global i32 8
// CHECK: @alignof_long_double = dso_local global i32 8
int sizeof_long = sizeof(long);
int sizeof_ptr = sizeof(void *);
int sizeof_wchar = sizeof(__WCHAR_TYPE__);
int sizeof_long_double = sizeof(long double);
int sizeof_va_list = sizeof(va_list);
int alignof_double = _Alignof(double);
int alignof_long_long = _Alignof(long long);
int alignof_long_double = _Alignof(long double);

// char is signed on i386 Windows and UEFI.
// CHECK: @char_is_signed = dso_local global i32 1
int char_is_signed = (char)-1 < 0;

// 32-bit COFF prepends "_" to C symbols.
#define STR2(x) #x
#define STR(x) STR2(x)
// CHECK: @user_label_prefix = dso_local global [2 x i8] c"_\00"
char user_label_prefix[] = STR(__USER_LABEL_PREFIX__);

// CHECK-LABEL: define dso_local i32 @sum(i32 noundef %n, ...)
// CHECK: %ap = alloca ptr
// CHECK: call void @llvm.va_start.p0(ptr %ap)
// CHECK: load ptr, ptr %ap
// CHECK: getelementptr inbounds i8, ptr %{{.*}}, i32 4
int sum(int n, ...) {
  va_list ap;
  va_start(ap, n);
  int s = 0;
  for (int i = 0; i < n; i++)
    s += va_arg(ap, int);
  va_end(ap);
  return s;
}

// Small power-of-2 structs (<= 8 bytes) are returned in EAX / EDX:EAX.
struct small4 {
  int a;
};
struct small8 {
  int a, b;
};
// Single-float struct is returned in integer EAX (Win32 MSVC ABI, not x87 ST0).
struct float1 {
  float f;
};
// Structs > 8 bytes (or non-power-of-2) are returned indirectly via sret.
struct larger {
  int a, b, c;
};
// Over-aligned structs (> 4-byte alignment) are passed indirectly on Win32.
struct __attribute__((aligned(16))) overaligned {
  int a;
};

// CHECK-LABEL: define dso_local i32 @ret_small4()
struct small4 ret_small4(void) {
  struct small4 s = {1};
  return s;
}

// CHECK-LABEL: define dso_local i64 @ret_small8()
struct small8 ret_small8(void) {
  struct small8 s = {1, 2};
  return s;
}

// CHECK-LABEL: define dso_local i32 @ret_float1()
struct float1 ret_float1(void) {
  struct float1 s = {1.0f};
  return s;
}

// CHECK-LABEL: define dso_local void @ret_larger(ptr dead_on_unwind noalias writable sret(%struct.larger) align 4 %agg.result)
struct larger ret_larger(void) {
  struct larger s = {1, 2, 3};
  return s;
}

// CHECK-LABEL: define dso_local i32 @pass_overaligned(ptr {{.*}}align 16 dead_on_return{{.*}} %s)
int pass_overaligned(struct overaligned s) { return s.a; }
