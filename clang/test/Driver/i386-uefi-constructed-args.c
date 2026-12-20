// RUN: %clang -### --target=i386-unknown-uefi -mno-incremental-linker-compatible -g -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=CHECK --implicit-check-not=-pic-level --implicit-check-not=-funwind-tables %s
// RUN: %clang_cl -### --target=i386-unknown-uefi -mno-incremental-linker-compatible -g -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=CHECK --implicit-check-not=-pic-level --implicit-check-not=-funwind-tables %s
// CHECK: "-cc1"
// CHECK-SAME: "-triple" "i386-unknown-uefi"
// CHECK-SAME: "-mrelocation-model" "static"
// CHECK-SAME: "-mframe-pointer=all"
// CHECK-SAME: "-gcodeview"
// CHECK-SAME: "-fms-extensions"
// CHECK-SAME: "-fno-threadsafe-statics"
// CHECK-NEXT: "/nologo"
// CHECK-SAME: "/subsystem:efi_application"
// CHECK-SAME: "/entry:EfiMain"
// CHECK-SAME: "/tsaware:no"
// CHECK-SAME: "/safeseh:no"
// CHECK-SAME: "/debug"
// CHECK-SAME: "/Brepro"

// 32-bit COFF UEFI forces static relocation model (PE base relocations).
// RUN: %clang -### --target=i386-unknown-uefi -fPIC -c -- %s 2>&1 \
// RUN:     | FileCheck -check-prefixes=STATIC --implicit-check-not=-pic-level %s
// STATIC: "-cc1"
// STATIC-SAME: "-mrelocation-model" "static"

// RUN: %clang -### --target=i386-unknown-uefi -print-search-dirs 2>&1 \
// RUN:     | FileCheck -check-prefixes=PROGPATH %s
// PROGPATH: InstalledDir: [[DRIVER_INSTALLED_DIR:.*]]
// PROGPATH: programs: =[[DRIVER_INSTALLED_DIR]]
