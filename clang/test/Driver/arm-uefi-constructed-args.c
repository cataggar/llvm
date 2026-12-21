// RUN: %clang -### --target=thumbv7-unknown-uefi -mno-incremental-linker-compatible -g -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=CHECK %s
// RUN: %clang -### --target=armv7-unknown-uefi -mno-incremental-linker-compatible -g -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=CHECK %s
// RUN: %clang -### --target=arm-unknown-uefi -mno-incremental-linker-compatible -g -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=CHECK %s
// RUN: %clang_cl -### --target=thumbv7-unknown-uefi -mno-incremental-linker-compatible -g -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=CHECK %s
// RUN: %clang_cl -### --target=armv7-unknown-uefi -mno-incremental-linker-compatible -g -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=CHECK %s
// CHECK-NOT: warning:
// CHECK: "-cc1"
// CHECK-SAME: "-triple" "thumbv7-unknown-uefi"
// CHECK-SAME: "-mrelocation-model" "static"
// CHECK-SAME: "-mframe-pointer=all"
// CHECK-SAME: "-target-cpu" "cortex-a9"
// CHECK-SAME: "-target-feature" "+soft-float"
// CHECK-SAME: "-target-feature" "+soft-float-abi"
// CHECK-SAME: "-target-feature" "-vfp2"
// CHECK-SAME: "-target-feature" "-neon"
// CHECK-SAME: "-target-feature" "-fpregs"
// CHECK-SAME: "-target-abi" "aapcs"
// CHECK-SAME: "-msoft-float" "-mfloat-abi" "soft"
// CHECK-NOT: "-fno-signed-char"
// CHECK-SAME: "-fms-extensions"
// CHECK-NEXT: "/nologo"
// CHECK-SAME: "/subsystem:efi_application"
// CHECK-SAME: "/entry:EfiMain"
// CHECK-SAME: "/tsaware:no"
// CHECK-SAME: "/debug"
// CHECK-SAME: "/Brepro"

// Verify -fPIC does not override the static relocation model on 32-bit ARM UEFI.
// RUN: %clang -### --target=thumbv7-unknown-uefi -fPIC -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=STATIC %s
// STATIC: "-cc1"
// STATIC-SAME: "-mrelocation-model" "static"

// Verify explicit -mfloat-abi=hard and -mfloat-abi=softfp opt-in for firmware
// builds that explicitly enable VFP/NEON.
// RUN: %clang -### --target=thumbv7-unknown-uefi -mfloat-abi=hard -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=HARD %s
// HARD-NOT: warning:
// HARD: "-cc1"
// HARD-SAME: "-triple" "thumbv7-unknown-uefi"
// HARD-NOT: "-fpregs"
// HARD-NOT: "-msoft-float"
// HARD-SAME: "-mfloat-abi" "hard"

// RUN: %clang -### --target=thumbv7-unknown-uefi -mfloat-abi=hard -mfpu=vfpv3-d16 -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=HARD-D16 %s
// HARD-D16-NOT: warning:
// HARD-D16: "-cc1"
// HARD-D16-SAME: "-target-feature" "+vfp3d16"
// HARD-D16-SAME: "-target-feature" "-neon"
// HARD-D16-SAME: "-mfloat-abi" "hard"

// RUN: %clang -### --target=thumbv7-unknown-uefi -mfloat-abi=softfp -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=SOFTFP %s
// SOFTFP-NOT: warning:
// SOFTFP: "-cc1"
// SOFTFP-SAME: "-triple" "thumbv7-unknown-uefi"
// SOFTFP-SAME: "-target-feature" "+soft-float-abi"
// SOFTFP-NOT: "-fpregs"
// SOFTFP-NOT: "-msoft-float"
// SOFTFP-SAME: "-mfloat-abi" "soft"

// Verify -fstack-protector-strong works cleanly on ARM UEFI.
// RUN: %clang -### --target=thumbv7-unknown-uefi -fstack-protector-strong -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=SSP %s
// SSP-NOT: warning:
// SSP: "-cc1"
// SSP-SAME: "-stack-protector" "2"

// Reject unsupported COFF/ELF options (-mno-movt, -fropi, -frwpi).
// RUN: not %clang -### --target=thumbv7-unknown-uefi -mno-movt -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-NOMOVT %s
// ERR-NOMOVT: error: unsupported option '-mno-movt' for target 'thumbv7-unknown-uefi'

// RUN: not %clang -### --target=thumbv7-unknown-uefi -fropi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-ROPI %s
// ERR-ROPI: error: unsupported option '-fropi' for target 'thumbv7-unknown-uefi'

// RUN: not %clang -### --target=thumbv7-unknown-uefi -frwpi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-RWPI %s
// ERR-RWPI: error: unsupported option '-frwpi' for target 'thumbv7-unknown-uefi'

// Reject M-profile, R-profile, and pre-ARMv7 architectures cleanly.
// RUN: not %clang -### --target=thumbv6m-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V6M %s
// ERR-V6M: error: the target architecture 'thumbv6m' is not supported by the target 'thumbv6m-unknown-uefi'

// RUN: not %clang -### --target=thumbv7m-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V7M %s
// ERR-V7M: error: the target architecture 'thumbv7m' is not supported by the target 'thumbv7m-unknown-uefi'

// RUN: not %clang -### --target=armv7em-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V7EM %s
// ERR-V7EM: error: the target architecture 'thumbv7em' is not supported by the target 'thumbv7em-unknown-uefi'

// RUN: not %clang -### --target=thumbv8m.base-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V8MBASE %s
// RUN: not %clang -### --target=thumbv8m.base-unknown-uefi -mcpu=cortex-m23 -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V8MBASE %s
// ERR-V8MBASE: error: the target architecture 'thumbv8m.base' is not supported by the target 'thumbv8m.base-unknown-uefi'

// RUN: not %clang -### --target=thumbv8m.main-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V8MMAIN %s
// ERR-V8MMAIN: error: the target architecture 'thumbv8m.main' is not supported by the target 'thumbv8m.main-unknown-uefi'

// RUN: not %clang -### --target=armv7r-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V7R %s
// ERR-V7R: error: the target architecture 'thumbv7r' is not supported by the target 'thumbv7r-unknown-uefi'

// RUN: not %clang -### --target=thumbv5-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V5 %s
// ERR-V5: error: the target architecture 'thumbv5' is not supported by the target 'thumbv5-unknown-uefi'

// RUN: not %clang -### --target=armv6-unknown-uefi -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefix=ERR-V6 %s
// ERR-V6: error: the target architecture 'thumbv6' is not supported by the target 'thumbv6-unknown-uefi'

// RUN: %clang -### --target=thumbv7-unknown-uefi -print-search-dirs 2>&1 \
// RUN:     | FileCheck -check-prefixes=PROGPATH %s
// PROGPATH: InstalledDir: [[DRIVER_INSTALLED_DIR:.*]]
// PROGPATH: programs: =[[DRIVER_INSTALLED_DIR]]
