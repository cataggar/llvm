// RUN: %clang_cc1 -triple wasm32-unknown-unknown -target-feature +multivalue \
// RUN:   %s -emit-llvm -o - | FileCheck %s --check-prefixes=CHECK,CHECK32,NOSIMD
// RUN: %clang_cc1 -triple wasm32-unknown-unknown -target-feature +multivalue \
// RUN:   -target-feature +simd128 %s -emit-llvm -o - \
// RUN:   | FileCheck %s --check-prefixes=CHECK,CHECK32,SIMD
// RUN: %clang_cc1 -triple wasm64-unknown-unknown -target-feature +multivalue \
// RUN:   %s -emit-llvm -o - | FileCheck %s --check-prefixes=CHECK,CHECK64,NOSIMD
// RUN: %clang_cc1 -triple wasm64-unknown-unknown -target-feature +multivalue \
// RUN:   -target-feature +simd128 %s -emit-llvm -o - \
// RUN:   | FileCheck %s --check-prefixes=CHECK,CHECK64,SIMD

// Verify that the `wasm_multivalue` calling convention implements the
// wasm-multivalue classification described in the WebAssembly
// tool-conventions BasicCABI.md: aggregates are flattened into their leaf
// scalar/vector fields, integer fields >= 4 bytes form standalone i32/i64
// values, consecutive integer fields < 4 bytes are bit-packed into i32 units
// based on their in-memory offsets, floating-point fields are passed as
// individual f32/f64 values, and 128-bit vectors map to v128 (with simd128)
// or flattened lane fields (without simd128). Parameters needing more than 4
// integer values, more than 4 combined floating-point/v128 values, or more
// than 2 v128 values, and results needing more than 500 values, are passed
// indirectly. Function numbering follows the examples in the specification.

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;

// CHECK-LABEL: define wasm_multivalue void @f1mv()
__attribute__((wasm_multivalue))
void f1mv(void) {}

// CHECK-LABEL: define wasm_multivalue i32 @f2mv(float {{.*}}, double {{.*}})
__attribute__((wasm_multivalue))
int f2mv(float a, double b) { return (int)(a + b); }

// CHECK-LABEL: define wasm_multivalue i128 @f3mv(fp128
__attribute__((wasm_multivalue))
__int128 f3mv(long double x) { return (__int128)x; }

struct Foo4 { };
union Bar4 { };

// CHECK-LABEL: define wasm_multivalue void @f4mv()
__attribute__((wasm_multivalue))
union Bar4 f4mv(struct Foo4 x) { union Bar4 r; return r; }

struct Foo5 { int a; };
union Bar5 { int a; };

// CHECK-LABEL: define wasm_multivalue i32 @f5mv(i32
__attribute__((wasm_multivalue))
union Bar5 f5mv(struct Foo5 x) { union Bar5 r; r.a = x.a; return r; }

struct Foo6 { int a; int b; };

// CHECK-LABEL: define wasm_multivalue { i32, i32 } @f6mv(i32 {{.*}}, i32 {{.*}})
__attribute__((wasm_multivalue))
struct Foo6 f6mv(struct Foo6 x) { return x; }

// 32-bit integer fields are not packed together.
struct Foo7 { int a; int b; };
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @f7(i32 {{.*}}, i32 {{.*}})
__attribute__((wasm_multivalue))
struct Foo7 f7(struct Foo7 x) { return x; }

// CHECK-LABEL: define wasm_multivalue i128 @f8()
__attribute__((wasm_multivalue))
__int128 f8(void) { return 1; }

// Four 8-bit integer fields are bit-packed into a single i32 unit.
struct Rgba9 { uint8_t r; uint8_t g; uint8_t b; uint8_t a; };
// CHECK-LABEL: define wasm_multivalue i32 @f9(i32
__attribute__((wasm_multivalue))
struct Rgba9 f9(struct Rgba9 x) { return x; }

// Array elements are flattened and packed two 16-bit elements per i32.
struct Pixel10 { uint16_t channels[4]; };
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @f10(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Pixel10 f10(struct Pixel10 x) { return x; }

// Floating-point fields are passed as individual values, never bit-packed.
struct Vec11 { float x; float y; float z; float w; };
// CHECK-LABEL: define wasm_multivalue { float, float, float, float } @f11(float {{.*}}, float {{.*}}, float {{.*}}, float {{.*}})
__attribute__((wasm_multivalue))
struct Vec11 f11(struct Vec11 x) { return x; }

// id and flags share an i32; next occupies a separate i32; scale is f32.
struct Entity12 { float scale; uint16_t id; uint16_t flags; uint32_t next; };
// CHECK-LABEL: define wasm_multivalue { float, i32, i32 } @f12(float {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Entity12 f12(struct Entity12 x) { return x; }

// A multi-member union of at most 8 bytes whose members all flatten to
// integer fields is a single integer field covering its size.
union Bits13 { uint32_t word; uint8_t bytes[4]; };
// CHECK-LABEL: define wasm_multivalue i32 @f13(i32
__attribute__((wasm_multivalue))
union Bits13 f13(union Bits13 x) { return x; }

// More than 4 integer values: passed indirectly, but returned directly.
struct Big14 { uint64_t a; uint64_t b; uint64_t c; uint64_t d; uint64_t e; };
// CHECK-LABEL: define wasm_multivalue { i64, i64, i64, i64, i64 } @f14(ptr {{.*}}byval(%struct.Big14)
__attribute__((wasm_multivalue))
struct Big14 f14(struct Big14 x) { return x; }

// Four coordinates fit exactly within the 4-integer parameter limit.
struct Point15 { int32_t x, y; };
struct Rectangle15 { struct Point15 min, max; };
// CHECK-LABEL: define wasm_multivalue { i32, i32, i32, i32 } @f15(i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Rectangle15 f15(struct Rectangle15 x) { return x; }

// A three-dimensional point is passed directly.
struct Point16 { int32_t x, y, z; };
// CHECK-LABEL: define wasm_multivalue { i32, i32, i32 } @f16(i32 {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Point16 f16(struct Point16 x) { return x; }

// The integer limit applies separately to each parameter.
// CHECK-LABEL: define wasm_multivalue void @f16pair(i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
void f16pair(struct Point16 a, struct Point16 b) { (void)a; (void)b; }

// Channels use two i32 values; tag occupies a third.
struct Pixel17 { uint16_t channels[4]; uint32_t tag; };
// CHECK-LABEL: define wasm_multivalue { i32, i32, i32 } @f17(i32 {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Pixel17 f17(struct Pixel17 x) { return x; }

// a, b, and c occupy separate i32 values.
struct Mixed18 { uint16_t a; uint32_t b; uint16_t c; };
// CHECK-LABEL: define wasm_multivalue { i32, i32, i32 } @f18(i32 {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Mixed18 f18(struct Mixed18 x) { return x; }

// The pointer and length occupy separate integer units on both wasm32/wasm64.
struct Buffer19 { void *data; uint16_t length; };
// CHECK32-LABEL: define wasm_multivalue { i32, i32 } @f19(i32 {{.*}}, i32
// CHECK64-LABEL: define wasm_multivalue { i64, i32 } @f19(i64 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Buffer19 f19(struct Buffer19 x) { return x; }

// An enum is classified as its underlying integer type.
enum Wide20 { wide_value = 1LL << 40 };
// CHECK-LABEL: define wasm_multivalue i64 @f20(i64
__attribute__((wasm_multivalue))
enum Wide20 f20(enum Wide20 x) { return x; }

// _Complex float flattens to two f32 fields.
// CHECK-LABEL: define wasm_multivalue { float, float } @f21(float {{.*}}, float
__attribute__((wasm_multivalue))
float _Complex f21(float _Complex x) { return x; }

// The argument exceeds the 4-value floating-point parameter limit, but the
// result is within the 500-value result limit.
struct FiveHundred26 { float values[500]; };
// CHECK-LABEL: define wasm_multivalue { float, float{{.*}} @f26(ptr {{.*}}byval(%struct.FiveHundred26)
__attribute__((wasm_multivalue))
struct FiveHundred26 f26(struct FiveHundred26 x) { return x; }

// Both the argument and result exceed their respective limits.
struct FiveHundredOne27 { float values[501]; };
// CHECK-LABEL: define wasm_multivalue void @f27(ptr {{.*}}sret(%struct.FiveHundredOne27) {{.*}}, ptr {{.*}}byval(%struct.FiveHundredOne27)
__attribute__((wasm_multivalue))
struct FiveHundredOne27 f27(struct FiveHundredOne27 x) { return x; }

// An integer unit covering only the three bytes of the object is loaded as a
// narrow integer; it is still a single i32 wasm value.
struct Three31 { uint8_t a; uint8_t b; uint8_t c; };
// CHECK-LABEL: define wasm_multivalue i24 @f31(i24
__attribute__((wasm_multivalue))
struct Three31 f31(struct Three31 x) { return x; }

// A long double field is treated as two consecutive 8-byte integer fields.
struct Quad32 { long double ld; };
// CHECK-LABEL: define wasm_multivalue { i64, i64 } @f32(i64 {{.*}}, i64
__attribute__((wasm_multivalue))
struct Quad32 f32(struct Quad32 x) { return x; }

// A gap left by alignment padding separates the values.
struct Gap33 { uint16_t a; double d; };
// CHECK-LABEL: define wasm_multivalue { i32, double } @f33(i32 {{.*}}, double
__attribute__((wasm_multivalue))
struct Gap33 f33(struct Gap33 x) { return x; }

// _Complex long double needs four integer values, which fits within the
// 4-integer parameter limit and is passed/returned directly.
// CHECK-LABEL: define wasm_multivalue { fp128, fp128 } @f34(fp128 {{.*}}, fp128
__attribute__((wasm_multivalue))
long double _Complex f34(long double _Complex x) { return x; }

// Verify direct call codegen for _Complex long double.
// CHECK-LABEL: define wasm_multivalue { fp128, fp128 } @call_f34(fp128 {{.*}}, fp128
// CHECK: call wasm_multivalue { fp128, fp128 } @f34(fp128 {{.*}}, fp128
__attribute__((wasm_multivalue))
long double _Complex call_f34(long double _Complex x) { return f34(x); }

// Four integer values and four floats fit within their independent limits.
struct Mix35 { uint64_t a[4]; float f[4]; };
// CHECK-LABEL: define wasm_multivalue { i64, i64, i64, i64, float, float, float, float } @f35(i64 {{.*}}, i64 {{.*}}, i64 {{.*}}, i64 {{.*}}, float {{.*}}, float {{.*}}, float {{.*}}, float
__attribute__((wasm_multivalue))
struct Mix35 f35(struct Mix35 x) { return x; }

// Five integer values exceed the integer parameter limit.
struct Mix36 { uint32_t a[5]; float f; };
// CHECK-LABEL: define wasm_multivalue { i32, i32, i32, i32, i32, float } @f36(ptr {{.*}}byval(%struct.Mix36)
__attribute__((wasm_multivalue))
struct Mix36 f36(struct Mix36 x) { return x; }

// _BitInt(24) has 4-byte storage and occupies a standalone i32; _BitInt(7)
// occupies a separate i32.
struct Bits37 { _BitInt(24) a; _BitInt(7) b; };
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @f37(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Bits37 f37(struct Bits37 x) { return x; }

// Unnamed bit-fields alone do not contribute values.
struct Pad38 { int : 4; };
// CHECK-LABEL: define wasm_multivalue void @f38()
__attribute__((wasm_multivalue))
struct Pad38 f38(struct Pad38 x) { return x; }

// 128-bit vectors: v128 with simd128, flattened lane fields without simd128.
typedef float Float4 __attribute__((vector_size(16)));
typedef float Float2 __attribute__((vector_size(8)));
typedef int8_t Bytes16 __attribute__((vector_size(16)));
typedef int16_t Shorts8 __attribute__((vector_size(16)));
typedef int64_t Long2 __attribute__((vector_size(16)));
typedef __int128 I128x1 __attribute__((vector_size(16)));

// SIMD-LABEL: define wasm_multivalue <4 x float> @f39(<4 x float>
// NOSIMD-LABEL: define wasm_multivalue { float, float, float, float } @f39(float {{.*}}, float {{.*}}, float {{.*}}, float
__attribute__((wasm_multivalue))
Float4 f39(Float4 x) { return x; }

// SIMD-LABEL: define wasm_multivalue <4 x float> @call_f39(<4 x float>
// SIMD: call wasm_multivalue <4 x float> @f39(<4 x float>
// NOSIMD-LABEL: define wasm_multivalue { float, float, float, float } @call_f39(float {{.*}}, float {{.*}}, float {{.*}}, float
// NOSIMD: call wasm_multivalue { float, float, float, float } @f39(float {{.*}}, float {{.*}}, float {{.*}}, float
__attribute__((wasm_multivalue))
Float4 call_f39(Float4 x) { return f39(x); }

struct Vector40 { int tag; Float4 value; };
// SIMD-LABEL: define wasm_multivalue { i32, <4 x float> } @f40(i32 {{.*}}, <4 x float>
// NOSIMD-LABEL: define wasm_multivalue { i32, float, float, float, float } @f40(i32 {{.*}}, float {{.*}}, float {{.*}}, float {{.*}}, float
__attribute__((wasm_multivalue))
struct Vector40 f40(struct Vector40 x) { return x; }

struct Vectors41 { Float4 values[3]; };
// SIMD-LABEL: define wasm_multivalue { <4 x float>, <4 x float>, <4 x float> } @f41(ptr {{.*}}byval(%struct.Vectors41)
// NOSIMD-LABEL: define wasm_multivalue { float, float, float, float, float, float, float, float, float, float, float, float } @f41(ptr {{.*}}byval(%struct.Vectors41)
__attribute__((wasm_multivalue))
struct Vectors41 f41(struct Vectors41 x) { return x; }

// A vector that is not 128 bits wide is classified INDIRECT.
// CHECK-LABEL: define wasm_multivalue void @f42(ptr {{.*}}sret(<2 x float>) {{.*}}, ptr {{.*}}byval(<2 x float>)
__attribute__((wasm_multivalue))
Float2 f42(Float2 x) { return x; }

// A multi-member union containing a vector fails to flatten.
union Vector43 { Float4 vector; uint64_t words[2]; };
// CHECK-LABEL: define wasm_multivalue void @f43(ptr {{.*}}sret(%union.Vector43) {{.*}}, ptr {{.*}}byval(%union.Vector43)
__attribute__((wasm_multivalue))
union Vector43 f43(union Vector43 x) { return x; }

// Exceeds the shared float/vector parameter limit in both modes.
struct VectorMix44 { int a, b; float f[4]; Float4 v[2]; };
// SIMD-LABEL: define wasm_multivalue { i32, i32, float, float, float, float, <4 x float>, <4 x float> } @f44(ptr {{.*}}byval(%struct.VectorMix44)
// NOSIMD-LABEL: define wasm_multivalue { i32, i32, float, float, float, float, float, float, float, float, float, float, float, float } @f44(ptr {{.*}}byval(%struct.VectorMix44)
__attribute__((wasm_multivalue))
struct VectorMix44 f44(struct VectorMix44 x) { return x; }

// Packing leaves the vector field at a misaligned offset.
struct __attribute__((packed)) PackedVector45 { char tag; Float4 value; };
// CHECK-LABEL: define wasm_multivalue void @f45(ptr {{.*}}sret(%struct.PackedVector45) {{.*}}, ptr {{.*}}byval(%struct.PackedVector45)
__attribute__((wasm_multivalue))
struct PackedVector45 f45(struct PackedVector45 x) { return x; }

// Without simd128, four byte lanes pack into each i32.
// SIMD-LABEL: define wasm_multivalue <16 x i8> @f46(<16 x i8>
// NOSIMD-LABEL: define wasm_multivalue { i32, i32, i32, i32 } @f46(i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
Bytes16 f46(Bytes16 x) { return x; }

// SIMD-LABEL: define wasm_multivalue <2 x i64> @f47(<2 x i64>
// NOSIMD-LABEL: define wasm_multivalue { i64, i64 } @f47(i64 {{.*}}, i64
__attribute__((wasm_multivalue))
Long2 f47(Long2 x) { return x; }

struct VectorMix48 { float f[3]; Float4 v; };
// SIMD-LABEL: define wasm_multivalue { float, float, float, <4 x float> } @f48(float {{.*}}, float {{.*}}, float {{.*}}, <4 x float>
// NOSIMD-LABEL: define wasm_multivalue { float, float, float, float, float, float, float } @f48(ptr {{.*}}byval(%struct.VectorMix48)
__attribute__((wasm_multivalue))
struct VectorMix48 f48(struct VectorMix48 x) { return x; }

struct VectorMix49 { float f[2]; Float4 v[2]; };
// SIMD-LABEL: define wasm_multivalue { float, float, <4 x float>, <4 x float> } @f49(float {{.*}}, float {{.*}}, <4 x float> {{.*}}, <4 x float>
// NOSIMD-LABEL: define wasm_multivalue { float, float, float, float, float, float, float, float, float, float } @f49(ptr {{.*}}byval(%struct.VectorMix49)
__attribute__((wasm_multivalue))
struct VectorMix49 f49(struct VectorMix49 x) { return x; }

// The union's i64 unit spans 8 bytes and overlaps tail at offset 5 -> INDIRECT.
union Five50 { uint8_t a[5]; uint8_t b[5]; };
struct UnionOverlap50 { union Five50 value; uint8_t tail; };
// CHECK-LABEL: define wasm_multivalue void @f50(ptr {{.*}}sret(%struct.UnionOverlap50) {{.*}}, ptr {{.*}}byval(%struct.UnionOverlap50)
__attribute__((wasm_multivalue))
struct UnionOverlap50 f50(struct UnionOverlap50 x) { return x; }

struct ManyBytes51 { Bytes16 values[7]; };
// SIMD-LABEL: define wasm_multivalue { <16 x i8>, <16 x i8>, <16 x i8>, <16 x i8>, <16 x i8>, <16 x i8>, <16 x i8> } @f51(ptr {{.*}}byval(%struct.ManyBytes51)
// NOSIMD-LABEL: define wasm_multivalue { i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32 } @f51(ptr {{.*}}byval(%struct.ManyBytes51)
__attribute__((wasm_multivalue))
struct ManyBytes51 f51(struct ManyBytes51 x) { return x; }

// Without simd128, two 16-bit lanes pack into each i32.
// SIMD-LABEL: define wasm_multivalue <8 x i16> @f52(<8 x i16>
// NOSIMD-LABEL: define wasm_multivalue { i32, i32, i32, i32 } @f52(i32 {{.*}}, i32 {{.*}}, i32 {{.*}}, i32
__attribute__((wasm_multivalue))
Shorts8 f52(Shorts8 x) { return x; }

// The vector is misaligned (offset 4) even though its individual float lanes
// are 4-byte aligned -> INDIRECT in both modes.
struct __attribute__((packed)) PackedLanes53 { float head; Float4 value; };
// CHECK-LABEL: define wasm_multivalue void @f53(ptr {{.*}}sret(%struct.PackedLanes53) {{.*}}, ptr {{.*}}byval(%struct.PackedLanes53)
__attribute__((wasm_multivalue))
struct PackedLanes53 f53(struct PackedLanes53 x) { return x; }

// A 128-bit vector with a non-standard lane type (__int128) flattens to v128
// with simd128, and fails to flatten without simd128.
// SIMD-LABEL: define wasm_multivalue <4 x i32> @vec_i128x1(<4 x i32>
// NOSIMD-LABEL: define wasm_multivalue void @vec_i128x1(ptr {{.*}}sret(<1 x i128>) {{.*}}, ptr {{.*}}byval(<1 x i128>)
__attribute__((wasm_multivalue))
I128x1 vec_i128x1(I128x1 x) { return x; }

// _Complex double flattens to two f64 fields.
// CHECK-LABEL: define wasm_multivalue { double, double } @complex_double(double {{.*}}, double
__attribute__((wasm_multivalue))
_Complex double complex_double(_Complex double x) { return x; }

// Complex integer types fail to flatten.
// CHECK-LABEL: define wasm_multivalue void @complex_int(ptr {{.*}}sret({ i32, i32 }) {{.*}}, ptr {{.*}}byval({ i32, i32 })
__attribute__((wasm_multivalue))
_Complex int complex_int(_Complex int x) { return x; }

// Nested aggregates are flattened recursively.
struct Nested { struct Foo6 inner; };
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @nested(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct Nested nested(struct Nested x) { return x; }

// Bit-fields fail to flatten.
struct Bitfield { int a : 4; int b : 4; };
// CHECK-LABEL: define wasm_multivalue void @bitfield(ptr {{.*}}sret(%struct.Bitfield)
__attribute__((wasm_multivalue))
struct Bitfield bitfield(void) { struct Bitfield r = {0, 0}; return r; }

// _Atomic-qualified fields fail to flatten.
struct AtomicField { _Atomic int a; };
// CHECK-LABEL: define wasm_multivalue void @atomic_field(ptr {{.*}}sret(%struct.AtomicField) {{.*}}, ptr {{.*}}byval(%struct.AtomicField)
__attribute__((wasm_multivalue))
struct AtomicField atomic_field(struct AtomicField x) { return x; }

// Packing that misaligns a field fails to flatten.
struct __attribute__((packed)) Packed { uint8_t a; uint32_t b; };
// CHECK-LABEL: define wasm_multivalue void @packed(ptr {{.*}}sret(%struct.Packed) {{.*}}, ptr {{.*}}byval(%struct.Packed)
__attribute__((wasm_multivalue))
struct Packed packed(struct Packed x) { return x; }

struct __attribute__((packed)) PackedArray { uint8_t c; uint32_t a[1]; };
// CHECK-LABEL: define wasm_multivalue void @packed_array(ptr {{.*}}sret(%struct.PackedArray) {{.*}}, ptr {{.*}}byval(%struct.PackedArray)
__attribute__((wasm_multivalue))
struct PackedArray packed_array(struct PackedArray x) { return x; }

struct __attribute__((packed)) PackedElement { uint8_t c; uint32_t i; };
struct __attribute__((packed)) AlignedArrayElement {
  uint8_t pad[3];
  struct PackedElement a[1];
};
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @aligned_array_element(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
struct AlignedArrayElement aligned_array_element(struct AlignedArrayElement x) { return x; }

struct __attribute__((packed)) MisalignedLaterElement {
  uint8_t pad[3];
  struct PackedElement a[2];
};
// CHECK-LABEL: define wasm_multivalue void @misaligned_later_element(ptr {{.*}}sret(%struct.MisalignedLaterElement) {{.*}}, ptr {{.*}}byval(%struct.MisalignedLaterElement)
__attribute__((wasm_multivalue))
struct MisalignedLaterElement misaligned_later_element(struct MisalignedLaterElement x) { return x; }

// c at offset 0 forms an i32 unit spanning [0, 4); the 4-byte union at offset
// 1 forms a standalone i32 spanning [1, 5) -> spans overlap -> INDIRECT.
struct __attribute__((packed)) PackedUnionArray {
  uint8_t c;
  union Bits13 a[1];
};
// CHECK-LABEL: define wasm_multivalue void @packed_union_array(ptr {{.*}}sret(%struct.PackedUnionArray) {{.*}}, ptr {{.*}}byval(%struct.PackedUnionArray)
__attribute__((wasm_multivalue))
struct PackedUnionArray packed_union_array(struct PackedUnionArray x) { return x; }

// A 2-byte multi-member union is exempt from natural alignment and packs with
// c into a single i32 unit narrowed to the 3-byte object size.
union SmallUnion { uint16_t s; uint8_t b[2]; };
struct __attribute__((packed)) PackedSmallUnionArray {
  uint8_t c;
  union SmallUnion a[1];
};
// CHECK-LABEL: define wasm_multivalue i24 @packed_small_union_array(i24
__attribute__((wasm_multivalue))
struct PackedSmallUnionArray packed_small_union_array(struct PackedSmallUnionArray x) { return x; }

// A zero-sized multi-member union contributes no fields.
union ZeroUnion { struct Foo4 a; struct Foo4 b; };
struct HasZeroUnion { union ZeroUnion u; float f; };
// CHECK-LABEL: define wasm_multivalue float @has_zero_union(float
__attribute__((wasm_multivalue))
struct HasZeroUnion has_zero_union(struct HasZeroUnion x) { return x; }

// Packing that leaves every field naturally aligned still flattens.
struct __attribute__((packed)) PackedPair { uint16_t a; uint16_t b; };
// CHECK-LABEL: define wasm_multivalue i32 @packed_pair(i32
__attribute__((wasm_multivalue))
struct PackedPair packed_pair(struct PackedPair x) { return x; }

// #pragma pack that misaligns a field fails to flatten.
#pragma pack(push, 1)
struct Pragma { uint8_t a; uint32_t b; };
#pragma pack(pop)
// CHECK-LABEL: define wasm_multivalue void @pragma_packed(ptr {{.*}}sret(%struct.Pragma) {{.*}}, ptr {{.*}}byval(%struct.Pragma)
__attribute__((wasm_multivalue))
struct Pragma pragma_packed(struct Pragma x) { return x; }

// Over-aligned members are fine as long as every field offset stays
// naturally aligned; classification depends only on the resulting layout.
struct Aligned { _Alignas(16) int a; };
// CHECK-LABEL: define wasm_multivalue i32 @aligned(i32
__attribute__((wasm_multivalue))
struct Aligned aligned(struct Aligned x) { return x; }

// Multi-member unions larger than 8 bytes fail to flatten.
union BigUnion { uint64_t a; uint8_t b[16]; };
// CHECK-LABEL: define wasm_multivalue void @big_union(ptr {{.*}}sret(%union.BigUnion) {{.*}}, ptr {{.*}}byval(%union.BigUnion)
__attribute__((wasm_multivalue))
union BigUnion big_union(union BigUnion x) { return x; }

// Multi-member unions with a floating-point member fail to flatten.
union FloatUnion { float f; uint32_t i; };
// CHECK-LABEL: define wasm_multivalue void @float_union(ptr {{.*}}sret(%union.FloatUnion) {{.*}}, ptr {{.*}}byval(%union.FloatUnion)
__attribute__((wasm_multivalue))
union FloatUnion float_union(union FloatUnion x) { return x; }

// A union with exactly one member flattens to that member's fields.
union OneFloat { float f; };
// CHECK-LABEL: define wasm_multivalue float @one_float(float
__attribute__((wasm_multivalue))
union OneFloat one_float(union OneFloat x) { return x; }

// Flexible array members fail to flatten.
struct Flexible { int a; int rest[]; };
// CHECK-LABEL: define wasm_multivalue void @flexible(ptr {{.*}}sret(%struct.Flexible) {{.*}}, ptr {{.*}}byval(%struct.Flexible)
__attribute__((wasm_multivalue))
struct Flexible flexible(struct Flexible x) { return x; }

// Zero-length arrays contribute no fields.
struct Foo13 { int empty_array[0]; };
// CHECK-LABEL: define wasm_multivalue void @f13b()
__attribute__((wasm_multivalue))
struct Foo13 f13b(struct Foo13 x) { return x; }

// Exact boundary for 2000 1-byte fields -> 500 i32 return values (direct) vs
// 2001 1-byte fields -> 501 i32 return values (indirect).
struct TwoThousandBytes { uint8_t b[2000]; };
// CHECK-LABEL: define wasm_multivalue { i32, i32{{.*}} @two_thousand_bytes(ptr {{.*}}byval(%struct.TwoThousandBytes)
__attribute__((wasm_multivalue))
struct TwoThousandBytes two_thousand_bytes(struct TwoThousandBytes x) { return x; }

struct TwoThousandOneBytes { uint8_t b[2001]; };
// CHECK-LABEL: define wasm_multivalue void @two_thousand_one_bytes(ptr {{.*}}sret(%struct.TwoThousandOneBytes) {{.*}}, ptr {{.*}}byval(%struct.TwoThousandOneBytes)
__attribute__((wasm_multivalue))
struct TwoThousandOneBytes two_thousand_one_bytes(struct TwoThousandOneBytes x) { return x; }

// Mixed integer + float aggregates (including 128-bit integer members).
struct WidePair { unsigned __int128 lo; double hi; };
// CHECK-LABEL: define wasm_multivalue { i64, i64, double } @wide_pair(i64 {{.*}}, i64 {{.*}}, double
__attribute__((wasm_multivalue))
struct WidePair wide_pair(struct WidePair x) { return x; }

struct DoubleWidePair { unsigned __int128 a; unsigned __int128 b; };
// CHECK-LABEL: define wasm_multivalue { i64, i64, i64, i64 } @double_wide_pair(i64 {{.*}}, i64 {{.*}}, i64 {{.*}}, i64
__attribute__((wasm_multivalue))
struct DoubleWidePair double_wide_pair(struct DoubleWidePair x) { return x; }

struct FiveFields { uint32_t a; uint64_t b; float c; double d; uint32_t e; };
// CHECK-LABEL: define wasm_multivalue { i32, i64, float, double, i32 } @five_fields(i32 {{.*}}, i64 {{.*}}, float {{.*}}, double {{.*}}, i32
__attribute__((wasm_multivalue))
struct FiveFields five_fields(struct FiveFields x) { return x; }

// Variadic arguments keep the "C" buffer convention; only the named
// arguments are flattened.
// CHECK-LABEL: define wasm_multivalue i32 @variadic(i32 {{.*}}, i32 {{.*}}, ...)
__attribute__((wasm_multivalue))
int variadic(struct Foo6 x, ...) { return x.a; }

// Test cross-calling-convention indirect calls.
typedef __attribute__((wasm_multivalue)) struct Foo6 (*mv_ptr)(struct Foo6);

// CHECK-LABEL: define void @indirect_call(
// CHECK: call wasm_multivalue {{(noundef )?}}{ i32, i32 } %{{.*}}(i32{{.*}}, i32
struct Foo6 indirect_call(mv_ptr fn, struct Foo6 x) {
  return fn(x);
}
