// RUN: %clang_cc1 -triple wasm32-unknown-unknown -target-feature +multivalue -fsyntax-only -verify=enabled %s
// RUN: %clang_cc1 -triple wasm32-unknown-unknown -target-feature +multivalue -target-feature +simd128 -fsyntax-only -verify=simd %s
// RUN: %clang_cc1 -triple wasm32-unknown-unknown -target-feature -multivalue -fsyntax-only -verify=disabled %s
// RUN: %clang_cc1 -triple x86_64-linux -fsyntax-only -verify=nonwasm %s

// disabled-error@+2 {{'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
// nonwasm-warning@+1 {{unknown attribute 'wasm_multivalue' ignored}}
__attribute__((wasm_multivalue))
void f1(void);

struct Pair { int a; int b; };

// disabled-error@+2 {{'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
// nonwasm-warning@+1 {{unknown attribute 'wasm_multivalue' ignored}}
__attribute__((wasm_multivalue))
struct Pair returns_pair(struct Pair x);

// The attribute can be applied to function pointer types.
// disabled-error@+2 {{'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
// nonwasm-warning@+1 {{unknown attribute 'wasm_multivalue' ignored}}
typedef __attribute__((wasm_multivalue)) struct Pair (*pair_fn_t)(struct Pair);

#if defined(__wasm__)
// Attribute should not take arguments. Only checked on wasm because on other
// targets the attribute is unknown and the diagnostic flow differs.
// enabled-error@+3 {{'wasm_multivalue' attribute takes no arguments}}
// simd-error@+2 {{'wasm_multivalue' attribute takes no arguments}}
// disabled-error@+1 {{'wasm_multivalue' attribute takes no arguments}}
__attribute__((wasm_multivalue(1)))
void takes_no_args(void);

typedef signed char Bytes16 __attribute__((vector_size(16)));

// Function-local target() attributes that change simd128 relative to the TU
// would produce inconsistent direct/indirect/cross-TU ABI signatures and are
// rejected.
// enabled-error@+2 {{the 'wasm_multivalue' calling convention cannot be combined with a 'target' attribute that enables the 'simd128' feature}}
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((wasm_multivalue, target("simd128")))
Bytes16 target_enables_simd128(Bytes16 x);

// Reverse attribute order and features that imply simd128 (relaxed-simd, fp16).
// enabled-error@+2 {{the 'wasm_multivalue' calling convention cannot be combined with a 'target' attribute that enables the 'simd128' feature}}
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((target("relaxed-simd"), wasm_multivalue))
Bytes16 target_relaxed_simd(Bytes16 x);

// enabled-error@+2 {{the 'wasm_multivalue' calling convention cannot be combined with a 'target' attribute that enables the 'simd128' feature}}
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((wasm_multivalue, target("fp16")))
Bytes16 target_fp16(Bytes16 x);

// Disabling simd128 locally in a +simd128 TU is likewise rejected.
// simd-error@+2 {{the 'wasm_multivalue' calling convention cannot be combined with a 'target' attribute that disables the 'simd128' feature}}
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((wasm_multivalue, target("no-simd128")))
Bytes16 target_disables_simd128(Bytes16 x);

// Disabling multivalue locally via target("no-multivalue") is rejected.
// enabled-error@+3 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
// simd-error@+2 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((wasm_multivalue, target("no-multivalue")))
void target_disables_multivalue(void);

// Unrelated target features that do not change simd128 or multivalue are OK.
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((wasm_multivalue, target("tail-call")))
Bytes16 target_unrelated(Bytes16 x);

// Typedef-derived wasm_multivalue function decl with mismatched target().
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
typedef __attribute__((wasm_multivalue)) Bytes16 mv_vec_fn_t(Bytes16);
// enabled-error@+1 {{the 'wasm_multivalue' calling convention cannot be combined with a 'target' attribute that enables the 'simd128' feature}}
__attribute__((target("simd128"))) mv_vec_fn_t target_via_typedef;

// Redeclaration adding a mismatched target("simd128").
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((wasm_multivalue)) Bytes16 target_redecl(Bytes16 x);
// enabled-error@+2 {{the 'wasm_multivalue' calling convention cannot be combined with a 'target' attribute that enables the 'simd128' feature}}
// disabled-error@+1 {{the 'wasm_multivalue' calling convention requires the 'multivalue' target feature to be enabled}}
__attribute__((wasm_multivalue, target("simd128"))) Bytes16 target_redecl(Bytes16 x) { return x; }
#endif
