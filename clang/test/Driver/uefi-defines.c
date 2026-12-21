// RUN: %clang -target x86_64-unknown-uefi %s -emit-llvm -S -c -o - | FileCheck %s
// RUN: %clang -target aarch64-unknown-uefi %s -emit-llvm -S -c -o - | FileCheck %s
// RUN: %clang -target armv7-unknown-uefi %s -emit-llvm -S -c -o - | FileCheck %s --check-prefixes=CHECK,ARM-UEFI
// RUN: %clang -target thumbv7-unknown-uefi %s -emit-llvm -S -c -o - | FileCheck %s --check-prefixes=CHECK,ARM-UEFI

// CHECK: __UEFI__defined
#ifdef __UEFI__
void __UEFI__defined(void) {}
#endif

// ARM-UEFI: __SOFTFP__defined
// ARM-UEFI-NOT: __ARM_PCS_VFP__defined
// ARM-UEFI-NOT: __ARM_NEON__defined
#if defined(__arm__) || defined(__thumb__)
#ifdef __SOFTFP__
void __SOFTFP__defined(void) {}
#endif
#ifdef __ARM_PCS_VFP
void __ARM_PCS_VFP__defined(void) {}
#endif
#ifdef __ARM_NEON
void __ARM_NEON__defined(void) {}
#endif
#endif
