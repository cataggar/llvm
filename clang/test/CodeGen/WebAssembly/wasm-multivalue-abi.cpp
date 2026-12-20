// RUN: %clang_cc1 -triple wasm32-unknown-unknown -target-feature +multivalue \
// RUN:   -std=c++20 %s -emit-llvm -o - | FileCheck %s

// Verify the C++ rules for the `wasm_multivalue` calling convention from the
// WebAssembly tool-conventions ItaniumLikeC++ABI.md. Function numbering
// follows the examples in the specification.

struct Empty23 {};

// An ordinary empty class-type member flattens to no fields.
struct Member23 { Empty23 e; };
// CHECK-LABEL: define wasm_multivalue void @_Z13f23_member_mv8Member23()
__attribute__((wasm_multivalue))
Member23 f23_member_mv(Member23 x) { return x; }

// Non-virtual base subobjects are flattened together with the fields of the
// complete object.
struct Base24 { int a; };
struct Derived24 : Base24 { int b; };
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @_Z3f249Derived24(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
Derived24 f24(Derived24 x) { return x; }

// An empty base contributes no fields.
struct EmptyBase24 : Empty23 { int value; };
// CHECK-LABEL: define wasm_multivalue i32 @_Z9f24_empty11EmptyBase24(i32
__attribute__((wasm_multivalue))
EmptyBase24 f24_empty(EmptyBase24 x) { return x; }

// A pointer to a member function is classified as its pointer and adjustment
// components, which are two 4-byte integer fields that do not share a unit.
struct Owner25 { void method(); };
using Method25 = void (Owner25::*)();
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @_Z3f25M7Owner25FvvE(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
Method25 f25(Method25 x) { return x; }

// A pointer to a data member is classified as ptrdiff_t.
using DataMember25 = int (Owner25::*);
// CHECK-LABEL: define wasm_multivalue i32 @_Z8f25_dataM7Owner25i(i32
__attribute__((wasm_multivalue))
DataMember25 f25_data(DataMember25 x) { return x; }

// An empty [[no_unique_address]] class-type member contributes no fields.
struct Overlapping28 { [[no_unique_address]] Empty23 e; int value; };
// CHECK-LABEL: define wasm_multivalue i32 @_Z3f2813Overlapping28(i32
__attribute__((wasm_multivalue))
Overlapping28 f28(Overlapping28 x) { return x; }

// Fields from distinct base subobjects are bit-packed together.
struct Left29 { unsigned short a; };
struct Right29 { unsigned short b; };
struct Multi29 : Left29, Right29 {};
// CHECK-LABEL: define wasm_multivalue i32 @_Z3f297Multi29(i32
__attribute__((wasm_multivalue))
Multi29 f29(Multi29 x) { return x; }

// Fields retain their offsets within the complete object, including a field
// allocated in the base subobject's tail padding (x at 0 -> i32; y at 4 and
// z at 5 -> packed i32).
struct PadBase30 { int x; char y; PadBase30() {} };
struct Reuse30 : PadBase30 { char z; };
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @_Z3f307Reuse30(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
Reuse30 f30(Reuse30 x) { return x; }

// An empty class is ignored even if it has a potentially-overlapping member.
struct OnlyOverlapping31 { [[no_unique_address]] Empty23 e; };
// CHECK-LABEL: define wasm_multivalue void @_Z3f3117OnlyOverlapping31()
__attribute__((wasm_multivalue))
OnlyOverlapping31 f31(OnlyOverlapping31 x) { return x; }

// An empty [[no_unique_address]] member whose own emptiness comes from a
// nested [[no_unique_address]] member (where std::is_empty is false but the
// Itanium ABI considers it empty) also contributes no fields.
struct NestedEmptyNUA { [[no_unique_address]] OnlyOverlapping31 o; int value; };
// CHECK-LABEL: define wasm_multivalue i32 @_Z16nested_empty_nua14NestedEmptyNUA(i32
__attribute__((wasm_multivalue))
NestedEmptyNUA nested_empty_nua(NestedEmptyNUA x) { return x; }

// Classes with virtual bases fail to flatten.
struct VBase { int a; };
struct VDerived : virtual VBase { int b; };
// CHECK-LABEL: define wasm_multivalue void @_Z12virtual_base8VDerived(ptr {{.*}}sret(%struct.VDerived)
__attribute__((wasm_multivalue))
VDerived virtual_base(VDerived x) { return x; }

// Types that are non-trivial for the purposes of calls are passed and
// returned indirectly.
struct NonTrivial {
  int a;
  NonTrivial(const NonTrivial &);
  NonTrivial() = default;
};
// CHECK-LABEL: define wasm_multivalue void @_Z11non_trivial10NonTrivial(ptr {{.*}}sret(%struct.NonTrivial) {{.*}}, ptr {{.*}}%x)
__attribute__((wasm_multivalue))
NonTrivial non_trivial(NonTrivial x) { return x; }

// A reference member is passed as a pointer to its referent.
struct Ref { int &r; };
// CHECK-LABEL: define wasm_multivalue {{.*}}i32 @_Z9referenceR3RefS_(ptr {{.*}}, i32
__attribute__((wasm_multivalue))
int reference(Ref &y, Ref x) { return x.r; }

// Empty members may shift an integer unit's base to an offset that is not a
// multiple of 4; a (offset 2) and b (offset 4) share one i32 unit at offset 2.
struct Shifted32 { Empty23 pad[2]; unsigned short a; unsigned short b; };
// CHECK-LABEL: define wasm_multivalue i32 @_Z3f329Shifted32(i32
__attribute__((wasm_multivalue))
Shifted32 f32(Shifted32 x) { return x; }

// A value whose offset lies within the bytes of the preceding value's type
// (here, the i32 unit based at offset 2 reaches into the i32 unit at offset
// 4) is classified INDIRECT.
struct Overlap33 { Empty23 pad[2]; unsigned short a; unsigned int b; unsigned int c; };
// CHECK-LABEL: define wasm_multivalue void @_Z3f339Overlap33(ptr {{.*}}sret(%struct.Overlap33) {{.*}}, ptr {{.*}}byval(%struct.Overlap33)
__attribute__((wasm_multivalue))
Overlap33 f33(Overlap33 x) { return x; }

// A non-empty [[no_unique_address]] member is flattened like an ordinary
// member; z reuses p's tail padding (p.x at 0, p.y at 4, z at 5).
struct MemberReuse34 { [[no_unique_address]] PadBase30 p; char z; };
// CHECK-LABEL: define wasm_multivalue { i32, i32 } @_Z3f3413MemberReuse34(i32 {{.*}}, i32
__attribute__((wasm_multivalue))
MemberReuse34 f34(MemberReuse34 x) { return x; }

// A multi-member union with an empty [[no_unique_address]] member flattens
// to a single 4-byte integer field.
union UnionEmptyNUA { [[no_unique_address]] Empty23 e; int x; };
// CHECK-LABEL: define wasm_multivalue i32 @_Z15union_empty_nua13UnionEmptyNUA(i32
__attribute__((wasm_multivalue))
UnionEmptyNUA union_empty_nua(UnionEmptyNUA x) { return x; }

// Verify Itanium mangling distinguishes wasm_multivalue function pointer types
// from default C function pointer types (avoiding template/overload collisions).
struct ManglePair { int a; int b; };
template <class F>
__attribute__((wasm_multivalue)) ManglePair call_fn(F fn, ManglePair x) {
  return fn(x);
}
using CPtr = ManglePair (*)(ManglePair);
using MVPtr = __attribute__((wasm_multivalue)) ManglePair (*)(ManglePair);
ManglePair c_pair_fn(ManglePair x);
__attribute__((wasm_multivalue)) ManglePair mv_pair_fn(ManglePair x);

// CHECK-LABEL: define wasm_multivalue { i32, i32 } @_Z19test_mangle_both_cc10ManglePair(i32 {{.*}}, i32
// CHECK: call wasm_multivalue { i32, i32 } @_Z7call_fnIPF10ManglePairS0_EES0_T_S0_(
// CHECK: call wasm_multivalue { i32, i32 } @_Z7call_fnIPU15wasm_multivalueF10ManglePairS0_EES0_T_S0_(
__attribute__((wasm_multivalue))
ManglePair test_mangle_both_cc(ManglePair x) {
  ManglePair a = call_fn<CPtr>(&c_pair_fn, x);
  return call_fn<MVPtr>(&mv_pair_fn, a);
}

// CHECK-LABEL: define void @_Z12overload_ptrPFvvE(
void overload_ptr(void (*fn)()) { fn(); }
// CHECK-LABEL: define void @_Z12overload_ptrPU15wasm_multivalueFvvE(
void overload_ptr(__attribute__((wasm_multivalue)) void (*fn)()) { fn(); }

// Verify deeply nested multi-member unions and empty structs are memoized and
// do not cause exponential compile-time blowup (2^22 without memoization).
template <int N> union DeepIntUnion { DeepIntUnion<N - 1> a, b; };
template <> union DeepIntUnion<0> { unsigned char v; };
// CHECK-LABEL: define wasm_multivalue i8 @_Z14deep_int_union12DeepIntUnionILi22EE(i8
__attribute__((wasm_multivalue))
DeepIntUnion<22> deep_int_union(DeepIntUnion<22> x) { return x; }

template <int N> union DeepFloatUnion { DeepFloatUnion<N - 1> a, b; };
template <> union DeepFloatUnion<0> { float v; };
// CHECK-LABEL: define wasm_multivalue void @_Z16deep_float_union14DeepFloatUnionILi22EE(ptr {{.*}}sret(%union.DeepFloatUnion) {{.*}}, ptr {{.*}}byval(%union.DeepFloatUnion)
__attribute__((wasm_multivalue))
DeepFloatUnion<22> deep_float_union(DeepFloatUnion<22> x) { return x; }

template <int N> struct DeepEmpty { DeepEmpty<N - 1> a, b; };
template <> struct DeepEmpty<0> {};
struct HasDeepEmpty { DeepEmpty<22> e; int x; };
// CHECK-LABEL: define wasm_multivalue i32 @_Z14has_deep_empty12HasDeepEmpty(i32
__attribute__((wasm_multivalue))
HasDeepEmpty has_deep_empty(HasDeepEmpty x) { return x; }
