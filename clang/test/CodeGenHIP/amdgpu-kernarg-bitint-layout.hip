// REQUIRES: amdgpu-registered-target, x86-registered-target
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -aux-triple amdgcn-amd-amdhsa \
// RUN:   -fexperimental-max-bitint-width=1024 -x hip -emit-llvm -o - %s | FileCheck %s --check-prefix=HOST
// RUN: %clang_cc1 -fcuda-is-device -triple amdgcn-amd-amdhsa -aux-triple x86_64-unknown-linux-gnu \
// RUN:   -target-cpu gfx900 -fexperimental-max-bitint-width=1024 -x hip -S -o - %s | FileCheck %s --check-prefix=DEV

// Check that host hipSetupArgument offsets and device .amdgpu_metadata kernarg
// offsets agree for __int128 (16-byte aligned) as well as _BitInt(65),
// _BitInt(128), and _BitInt(129) (all 8-byte aligned on x86_64/AMDGPU, with
// _BitInt(129) having size 24 rather than 32).

#define __global__ __attribute__((global))

struct dim3 { unsigned x, y, z; };
extern "C" int __hipPushCallConfiguration(dim3, dim3, __SIZE_TYPE__, void *);
extern "C" int hipLaunchByPtr(const void *);
extern "C" int hipSetupArgument(const void *, __SIZE_TYPE__, __SIZE_TYPE__);
extern "C" unsigned __hipPopCallConfiguration(dim3 *, dim3 *, __SIZE_TYPE__ *, void **);

// HOST-LABEL: define dso_local void @_Z18__device_stub__k65cDB65_Pi
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 1, i64 0)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 16, i64 8)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 8, i64 24)
__global__ void k65(char c, _BitInt(65) x, int *out) { *out = (int)x + c; }

// HOST-LABEL: define dso_local void @_Z19__device_stub__k128cDB128_Pi
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 1, i64 0)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 16, i64 8)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 8, i64 24)
__global__ void k128(char c, _BitInt(128) x, int *out) { *out = (int)x + c; }

// HOST-LABEL: define dso_local void @_Z19__device_stub__k129cDB129_Pi
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 1, i64 0)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 24, i64 8)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 8, i64 32)
__global__ void k129(char c, _BitInt(129) x, int *out) { *out = (int)x + c; }

// HOST-LABEL: define dso_local void @_Z20__device_stub__ki128cnPi
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 1, i64 0)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 16, i64 16)
// HOST: call i32 @hipSetupArgument(ptr %{{.*}}, i64 8, i64 32)
__global__ void ki128(char c, __int128 x, int *out) { *out = (int)x + c; }

// DEV: .amdgpu_metadata
// DEV:      .name:           c
// DEV-NEXT: .offset:         0
// DEV-NEXT: .size:           1
// DEV:      .offset:         8
// DEV-NEXT: .size:           16
// DEV:      .name:           out.coerce
// DEV-NEXT: .offset:         24
// DEV-NEXT: .size:           8
// DEV:      .name:           _Z3k65cDB65_Pi
//
// DEV:      .name:           c
// DEV-NEXT: .offset:         0
// DEV-NEXT: .size:           1
// DEV:      .offset:         8
// DEV-NEXT: .size:           16
// DEV:      .name:           out.coerce
// DEV-NEXT: .offset:         24
// DEV-NEXT: .size:           8
// DEV:      .name:           _Z4k128cDB128_Pi
//
// DEV:      .name:           c
// DEV-NEXT: .offset:         0
// DEV-NEXT: .size:           1
// DEV:      .offset:         8
// DEV-NEXT: .size:           24
// DEV:      .name:           out.coerce
// DEV-NEXT: .offset:         32
// DEV-NEXT: .size:           8
// DEV:      .name:           _Z4k129cDB129_Pi
//
// DEV:      .name:           c
// DEV-NEXT: .offset:         0
// DEV-NEXT: .size:           1
// DEV:      .name:           x
// DEV-NEXT: .offset:         16
// DEV-NEXT: .size:           16
// DEV:      .name:           out.coerce
// DEV-NEXT: .offset:         32
// DEV-NEXT: .size:           8
// DEV:      .name:           _Z5ki128cnPi
