// RUN: not %clang -target thumbv5-windows -mcpu=arm10tdmi %s -o /dev/null 2>&1 \
// RUN:   | FileCheck %s
// RUN: not %clang -target thumbv5-unknown-uefi -mcpu=arm10tdmi %s -o /dev/null 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CHECK-UEFI
// RUN: not %clang -target thumbv5-unknown-uefi %s -o /dev/null 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CHECK-UEFI

// CHECK: error: the target architecture 'thumbv5' is not supported by the target 'thumbv5-unknown-windows-msvc
// CHECK-UEFI: error: the target architecture 'thumbv5' is not supported by the target 'thumbv5-unknown-uefi'

