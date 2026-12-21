// RUN: %clang_cc1 -triple thumbv7-unknown-uefi -target-abi aapcs -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,SOFT
// RUN: %clang --target=thumbv7-unknown-uefi -S -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,SOFT
// RUN: %clang_cc1 -triple thumbv7-unknown-uefi -target-abi aapcs -mfloat-abi hard -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,HARD
// RUN: %clang --target=thumbv7-unknown-uefi -mfloat-abi=softfp -DTEST_PCS_VFP -S -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,SOFT,PCS-VFP
// RUN: %clang --target=thumbv7-unknown-uefi -mfloat-abi=hard -DTEST_PCS_AAPCS -S -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,HARD,PCS-AAPCS
// RUN: %clang --target=thumbv7-unknown-uefi -O2 -S -o - %s | FileCheck %s --check-prefix=ASM-SOFT
// RUN: %clang --target=thumbv7-unknown-uefi -mfloat-abi=softfp -DTEST_PCS_VFP -O2 -S -o - %s | FileCheck %s --check-prefix=ASM-SOFTFP
// RUN: %clang --target=thumbv7-unknown-uefi -fstack-protector-strong -O2 -S -o - %s | FileCheck %s --check-prefix=ASM-SSP

// thumbv7-unknown-uefi follows the UEFI 2.11 section 2.3.5 AArch32 ABI:
// 32-bit ILP32, 2-byte unsigned short wchar_t, signed char, char* va_list,
// and base AAPCS soft-float with hardware FP/SIMD disabled by default (while
// still supporting explicit -mfloat-abi=hard / -mfloat-abi=softfp and pcs()).

#include <stdarg.h>

// CHECK: @sizeof_long = {{.*}}global i32 4
// CHECK: @sizeof_wchar = {{.*}}global i32 2
// CHECK: @sizeof_long_double = {{.*}}global i32 8
// CHECK: @sizeof_va_list = {{.*}}global i32 4
int sizeof_long = sizeof(long);
int sizeof_wchar = sizeof(__WCHAR_TYPE__);
int sizeof_long_double = sizeof(long double);
int sizeof_va_list = sizeof(va_list);

// char is signed on ARM Windows and UEFI.
// CHECK: @char_is_signed = {{.*}}global i32 1
int char_is_signed = (char)-1 < 0;

// SOFT-LABEL: define dso_local arm_aapcscc i32 @sum(i32 noundef %n, ...)
// HARD-LABEL: define dso_local arm_aapcs_vfpcc i32 @sum(i32 noundef %n, ...)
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

struct point {
  int x, y, z, w;
};

// SOFT-LABEL: define dso_local arm_aapcscc void @make_point(ptr dead_on_unwind noalias writable sret(%struct.point) align 4 %agg.result, i32 noundef %x)
// HARD-LABEL: define dso_local arm_aapcs_vfpcc void @make_point(ptr dead_on_unwind noalias writable sret(%struct.point) align 4 %agg.result, i32 noundef %x)
struct point make_point(int x) {
  struct point p = {x, x + 1, x + 2, x + 3};
  return p;
}

// Verify default soft-float emits NO NEON/VFP instructions on integer
// aggregate copies (UEFI 2.11 section 2.3.5).
struct big_agg {
  int a[16];
};

// ASM-SOFT-LABEL: copy_big_agg:
// ASM-SOFT-NOT: vld
// ASM-SOFT-NOT: vst
// ASM-SOFT-NOT: vmov
// ASM-SOFT: ldm.w
// ASM-SOFT-NOT: vld
// ASM-SOFT-NOT: vst
// ASM-SOFT: .seh_endproc
void copy_big_agg(struct big_agg *dst, const struct big_agg *src) {
  *dst = *src;
}

// SOFT-LABEL: define dso_local arm_aapcscc float @add_f32(float noundef %a, float noundef %b)
// HARD-LABEL: define dso_local arm_aapcs_vfpcc float @add_f32(float noundef %a, float noundef %b)
// ASM-SOFT-LABEL: add_f32:
// ASM-SOFT-NOT: vadd
// ASM-SOFT-NOT: vmov
// ASM-SOFT: __addsf3
float add_f32(float a, float b) {
  return a + b;
}

#ifdef TEST_PCS_VFP
// PCS-VFP-LABEL: define dso_local arm_aapcs_vfpcc float @add_f32_vfp(float noundef %a, float noundef %b)
// ASM-SOFTFP-LABEL: add_f32_vfp:
// ASM-SOFTFP: vadd.f32 s0, s0, s1
__attribute__((pcs("aapcs-vfp"))) float add_f32_vfp(float a, float b) {
  return a + b;
}
#endif

#ifdef TEST_PCS_AAPCS
// PCS-AAPCS-LABEL: define dso_local arm_aapcscc float @add_f32_aapcs(float noundef %a, float noundef %b)
__attribute__((pcs("aapcs"))) float add_f32_aapcs(float a, float b) {
  return a + b;
}
#endif

extern void sink(char *);
// ASM-SSP-LABEL: ssp_user:
// ASM-SSP: movw {{r[0-9]+}}, :lower16:__stack_chk_guard
// ASM-SSP-NEXT: movt {{r[0-9]+}}, :upper16:__stack_chk_guard
// ASM-SSP: bl __stack_chk_fail
void ssp_user(void) {
  char buf[32];
  sink(buf);
}
