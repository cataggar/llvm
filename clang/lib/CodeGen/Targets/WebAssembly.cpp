//===- WebAssembly.cpp ----------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "ABIInfoImpl.h"
#include "TargetInfo.h"
#include "clang/AST/RecordLayout.h"
#include "clang/Basic/DiagnosticFrontend.h"

using namespace clang;
using namespace clang::CodeGen;

//===----------------------------------------------------------------------===//
// WebAssembly ABI Implementation
//
// This is a very simple ABI that relies a lot on DefaultABIInfo.
//===----------------------------------------------------------------------===//

class WebAssemblyABIInfo final : public ABIInfo {
  DefaultABIInfo defaultInfo;
  WebAssemblyABIKind Kind;

public:
  explicit WebAssemblyABIInfo(CodeGen::CodeGenTypes &CGT,
                              WebAssemblyABIKind Kind)
      : ABIInfo(CGT), defaultInfo(CGT), Kind(Kind) {}

private:
  ABIArgInfo classifyReturnType(QualType RetTy, bool UseMultivalue) const;
  ABIArgInfo classifyArgumentType(QualType Ty, bool UseMultivalue) const;
  ABIArgInfo classifyMultivalueType(QualType Ty, bool IsReturn) const;

  // DefaultABIInfo's classifyReturnType and classifyArgumentType are
  // non-virtual, but computeInfo and EmitVAArg are virtual, so we
  // overload them.
  void computeInfo(CGFunctionInfo &FI) const override {
    bool IsMultivalue =
        FI.getCallingConvention() == llvm::CallingConv::WASM_Multivalue;
    if (!getCXXABI().classifyReturnType(FI))
      FI.getReturnInfo() = classifyReturnType(FI.getReturnType(), IsMultivalue);
    // Variadic arguments are passed through the caller-allocated buffer using
    // the "C" convention; they are never flattened by wasm-multivalue.
    unsigned NumRequiredArgs = FI.getNumRequiredArgs();
    unsigned ArgIdx = 0;
    for (auto &Arg : FI.arguments()) {
      Arg.info = classifyArgumentType(Arg.type,
                                      IsMultivalue && ArgIdx < NumRequiredArgs);
      ++ArgIdx;
    }
  }

  RValue EmitVAArg(CodeGenFunction &CGF, Address VAListAddr, QualType Ty,
                   AggValueSlot Slot) const override;
};

class WebAssemblyTargetCodeGenInfo final : public TargetCodeGenInfo {
public:
  explicit WebAssemblyTargetCodeGenInfo(CodeGen::CodeGenTypes &CGT,
                                        WebAssemblyABIKind K)
      : TargetCodeGenInfo(std::make_unique<WebAssemblyABIInfo>(CGT, K)) {
    SwiftInfo =
        std::make_unique<SwiftABIInfo>(CGT, /*SwiftErrorInRegister=*/false);
  }

  void setTargetAttributes(const Decl *D, llvm::GlobalValue *GV,
                           CodeGen::CodeGenModule &CGM) const override {
    TargetCodeGenInfo::setTargetAttributes(D, GV, CGM);
    if (const auto *VD = dyn_cast_or_null<VarDecl>(D)) {
      auto *Global = cast<llvm::GlobalVariable>(GV);
      const auto *ModuleAttr = VD->getAttr<WebAssemblyImportModuleAttr>();
      const auto *NameAttr = VD->getAttr<WebAssemblyImportNameAttr>();
      if (ModuleAttr || NameAttr) {
        if (VD->isThisDeclarationADefinition() != VarDecl::DeclarationOnly) {
          bool IsExplicit = (ModuleAttr && !ModuleAttr->isInherited()) ||
                            (NameAttr && !NameAttr->isInherited());
          if (IsExplicit) {
            auto AttrLoc = ModuleAttr ? ModuleAttr->getLocation()
                                      : NameAttr->getLocation();
            CGM.getDiags().Report(AttrLoc, diag::err_fe_backend_unsupported)
                << "import attribute cannot be applied to a definition";
          }
          return;
        }
        if (Global->getAddressSpace() == 0) {
          auto AttrLoc =
              ModuleAttr ? ModuleAttr->getLocation() : NameAttr->getLocation();
          CGM.getDiags().Report(AttrLoc, diag::err_fe_backend_unsupported)
              << "import attribute cannot be applied to a non-wasm-variable "
                 "global";
          return;
        }
        if (ModuleAttr)
          Global->addAttribute("wasm-import-module",
                               ModuleAttr->getImportModule());
        if (NameAttr)
          Global->addAttribute("wasm-import-name", NameAttr->getImportName());
      }
      if (const auto *Attr = VD->getAttr<WebAssemblyExportNameAttr>()) {
        Global->addAttribute("wasm-export-name", Attr->getExportName());
      }
    } else if (const auto *FD = dyn_cast_or_null<FunctionDecl>(D)) {
      auto *Fn = cast<llvm::Function>(GV);
      const auto *ModuleAttr = FD->getAttr<WebAssemblyImportModuleAttr>();
      const auto *NameAttr = FD->getAttr<WebAssemblyImportNameAttr>();
      if (ModuleAttr || NameAttr) {
        if (FD->isThisDeclarationADefinition()) {
          bool IsExplicit = (ModuleAttr && !ModuleAttr->isInherited()) ||
                            (NameAttr && !NameAttr->isInherited());
          if (IsExplicit) {
            auto AttrLoc = ModuleAttr ? ModuleAttr->getLocation()
                                      : NameAttr->getLocation();
            CGM.getDiags().Report(AttrLoc, diag::err_fe_backend_unsupported)
                << "import attribute cannot be applied to a definition";
            auto *NonConstFD = const_cast<FunctionDecl *>(FD);
            NonConstFD->dropAttr<WebAssemblyImportModuleAttr>();
            NonConstFD->dropAttr<WebAssemblyImportNameAttr>();
          }
          return;
        }
        if (ModuleAttr)
          Fn->addFnAttr("wasm-import-module", ModuleAttr->getImportModule());
        if (NameAttr)
          Fn->addFnAttr("wasm-import-name", NameAttr->getImportName());
      }
      if (const auto *Attr = FD->getAttr<WebAssemblyExportNameAttr>()) {
        Fn->addFnAttr("wasm-export-name", Attr->getExportName());
      }

      if (!FD->doesThisDeclarationHaveABody() && !FD->hasPrototype())
        Fn->addFnAttr("no-prototype");
    }
  }

  /// Return the WebAssembly externref reference type.
  virtual llvm::Type *getWasmExternrefReferenceType() const override {
    return llvm::Type::getWasm_ExternrefTy(getABIInfo().getVMContext());
  }
  /// Return the WebAssembly funcref reference type.
  virtual llvm::Type *getWasmFuncrefReferenceType() const override {
    return llvm::Type::getWasm_FuncrefTy(getABIInfo().getVMContext());
  }
};

namespace {

/// A scalar leaf field (or 128-bit vector field when simd128 is enabled) of a
/// type flattened for the wasm-multivalue calling convention.
struct MVField {
  enum class FieldKind { Int, F32, F64, V128 };

  CharUnits Offset;
  FieldKind Kind;
  CharUnits Size;
  llvm::Type *VecIRTy = nullptr;
};

/// A single WebAssembly value produced by classifying flattened fields.
struct MVValue {
  enum class ValueKind { I32, I64, F32, F64, V128 };

  CharUnits Offset;
  ValueKind Kind;
  llvm::Type *VecIRTy = nullptr;
};

/// The result of mapping flattened fields onto WebAssembly values.
struct MVClassification {
  SmallVector<MVValue, 8> Values;
  unsigned NumInt = 0;
  unsigned NumFP = 0;
  unsigned NumV128 = 0;
};

/// State shared across recursive wasm-multivalue flattening of a single type,
/// including memoization caches to prevent exponential blowup on deeply nested
/// unions or empty records.
struct MVFlattenContext {
  ASTContext &Ctx;
  llvm::LLVMContext &VMCtx;
  bool HasSIMD128;
  /// Memoizes whether a canonical type flattens at offset 0 to non-overlapping
  /// integer-only fields (for multi-member union validation).
  llvm::DenseMap<CanQualType, bool> UnionIntMemberCache;
  /// Memoizes canonical record types that validly flatten to zero fields.
  llvm::DenseSet<CanQualType> ZeroFieldRecordCache;
};

} // namespace

static constexpr unsigned MaxMVParamIntValues = 4;
static constexpr unsigned MaxMVParamFPAndV128Values = 4;
static constexpr unsigned MaxMVParamV128Values = 2;
static constexpr unsigned MaxMVReturnValues = 500;

/// Flattening an aggregate with more fields than this is guaranteed to
/// produce more than MaxMVReturnValues values: every field occupies at least
/// one byte, and integer fields smaller than 4 bytes pack into at most 4-byte
/// i32 units (while fields of 4 bytes or more, floats, and vectors each form
/// their own value), so each value covers at most 4 fields. That exceeds the
/// wasm-multivalue 500-value result limit, and definitely the parameter limits,
/// so flattening can fail early without changing the classification in either
/// position.
static constexpr unsigned MaxMVFlattenedFields = MaxMVReturnValues * 4;

/// Append a flattened scalar field, which must lie at an offset that is a
/// multiple of its natural alignment (equal to its size for every flattened
/// scalar field). Returns false for unnaturally aligned fields, e.g. when the
/// layout was altered by __attribute__((packed)) or #pragma pack.
static bool pushMVField(SmallVectorImpl<MVField> &Fields, CharUnits Offset,
                        MVField::FieldKind Kind, CharUnits Size) {
  if (Fields.size() >= MaxMVFlattenedFields || !Offset.isMultipleOf(Size))
    return false;
  Fields.push_back({Offset, Kind, Size});
  return true;
}

static bool flattenMVFields(MVFlattenContext &FC, QualType Ty, CharUnits Offset,
                            SmallVectorImpl<MVField> &Fields);

/// Sort flattened fields by increasing offset and verify that no two fields
/// overlap in memory.
static bool sortAndCheckMVFieldOverlap(SmallVectorImpl<MVField> &Fields) {
  llvm::stable_sort(Fields, [](const MVField &A, const MVField &B) {
    return A.Offset < B.Offset;
  });
  for (auto [A, B] : llvm::zip(Fields, llvm::drop_begin(Fields)))
    if (B.Offset < A.Offset + A.Size)
      return false;
  return true;
}

/// An empty [[no_unique_address]] C++ class-type member contributes no fields
/// and is not subject to the flattening restrictions.
static bool isEmptyNoUniqueAddressField(ASTContext &Ctx, const FieldDecl *FD) {
  return FD->hasAttr<NoUniqueAddressAttr>() &&
         FD->getType()->getAsCXXRecordDecl() &&
         isEmptyRecord(Ctx, FD->getType(), /*AllowArrays=*/true);
}

/// Check whether \p Elt is a valid lane element type for a 128-bit vector
/// (an 8-, 16-, 32-, or 64-bit integer, float, or double). On success, sets
/// \p Kind, \p EltSize, and \p EltIRTy and returns true.
static bool classifyMVVectorLaneType(ASTContext &Ctx, llvm::LLVMContext &VMCtx,
                                     QualType Elt, MVField::FieldKind &Kind,
                                     CharUnits &EltSize, llvm::Type *&EltIRTy) {
  if (Elt->isRealFloatingType()) {
    switch (Elt->castAs<BuiltinType>()->getKind()) {
    case BuiltinType::Float:
      Kind = MVField::FieldKind::F32;
      EltSize = CharUnits::fromQuantity(4);
      EltIRTy = llvm::Type::getFloatTy(VMCtx);
      return true;
    case BuiltinType::Double:
      Kind = MVField::FieldKind::F64;
      EltSize = CharUnits::fromQuantity(8);
      EltIRTy = llvm::Type::getDoubleTy(VMCtx);
      return true;
    default:
      return false;
    }
  }
  if (Elt->isIntegerType() && !Elt->isBooleanType()) {
    uint64_t Bits = 0;
    if (const auto *BI = Elt->getAs<BitIntType>())
      Bits = BI->getNumBits();
    else
      Bits = Ctx.getTypeSize(Elt);
    if (Bits == 8 || Bits == 16 || Bits == 32 || Bits == 64) {
      Kind = MVField::FieldKind::Int;
      EltSize = CharUnits::fromQuantity(Bits / 8);
      EltIRTy = llvm::IntegerType::get(VMCtx, Bits);
      return true;
    }
  }
  return false;
}

/// Flatten a vector type at byte offset \p Offset. Only 128-bit vectors
/// flatten: with simd128 they become a single v128 field; without simd128 they
/// flatten into lane fields if their element type is an 8-, 16-, 32-, or
/// 64-bit integer, float, or double. The vector's natural alignment is checked
/// in both modes.
static bool flattenMVVectorFields(MVFlattenContext &FC, const VectorType *VT,
                                  QualType Ty, CharUnits Offset,
                                  SmallVectorImpl<MVField> &Fields) {
  ASTContext &Ctx = FC.Ctx;
  llvm::LLVMContext &VMCtx = FC.VMCtx;
  bool HasSIMD128 = FC.HasSIMD128;
  if (Ctx.getTypeSize(Ty) != 128)
    return false;

  CharUnits VecAlign = Ctx.getTypeUnadjustedAlignInChars(Ty);
  if (!Offset.isMultipleOf(VecAlign))
    return false;

  MVField::FieldKind LaneKind = MVField::FieldKind::Int;
  CharUnits LaneSize;
  llvm::Type *LaneIRTy = nullptr;
  bool ValidLane = !VT->isPackedVectorBoolType(Ctx) &&
                   classifyMVVectorLaneType(Ctx, VMCtx, VT->getElementType(),
                                            LaneKind, LaneSize, LaneIRTy);

  if (HasSIMD128) {
    if (Fields.size() >= MaxMVFlattenedFields)
      return false;
    // Use the vector's own legal Wasm v128 IR type when its element type is a
    // standard lane type; otherwise coerce via <4 x i32> so the backend always
    // lowers it as a single v128 value with the bits of v128.load.
    llvm::Type *VecIRTy =
        ValidLane
            ? llvm::FixedVectorType::get(LaneIRTy, VT->getNumElements())
            : llvm::FixedVectorType::get(llvm::Type::getInt32Ty(VMCtx), 4);
    Fields.push_back({Offset, MVField::FieldKind::V128,
                      CharUnits::fromQuantity(16), VecIRTy});
    return true;
  }

  if (!ValidLane)
    return false;

  unsigned N = VT->getNumElements();
  if (N * LaneSize.getQuantity() != 16 ||
      Fields.size() + N > MaxMVFlattenedFields)
    return false;
  for (unsigned I = 0; I != N; ++I)
    if (!pushMVField(Fields, Offset + LaneSize * I, LaneKind, LaneSize))
      return false;
  return true;
}

/// Flatten a union at byte offset \p Offset. A union with exactly one member
/// flattens to the flattened fields of that member. A union with more than
/// one member flattens to a single integer field covering the union's size,
/// if the union is at most 8 bytes and every member's flattened fields are
/// all integer fields.
static bool flattenMVUnionFields(MVFlattenContext &FC, const RecordDecl *RD,
                                 CharUnits Offset,
                                 SmallVectorImpl<MVField> &Fields) {
  ASTContext &Ctx = FC.Ctx;
  if (llvm::any_of(RD->fields(),
                   [](const FieldDecl *FD) { return FD->isBitField(); }))
    return false;
  auto Members = llvm::to_vector<4>(RD->fields());
  if (Members.empty())
    return true;
  if (Members.size() == 1) {
    if (isEmptyNoUniqueAddressField(Ctx, Members.front()))
      return true;
    return flattenMVFields(FC, Members.front()->getType(), Offset, Fields);
  }

  CharUnits Size = Ctx.getASTRecordLayout(RD).getSize();
  if (Size > CharUnits::fromQuantity(8))
    return false;
  for (const FieldDecl *FD : Members) {
    if (isEmptyNoUniqueAddressField(Ctx, FD))
      continue;
    CanQualType CanMemberTy = Ctx.getCanonicalType(FD->getType());
    auto It = FC.UnionIntMemberCache.find(CanMemberTy);
    bool MemberOK;
    if (It != FC.UnionIntMemberCache.end()) {
      MemberOK = It->second;
    } else {
      SmallVector<MVField, 8> MemberFields;
      MemberOK =
          flattenMVFields(FC, FD->getType(), CharUnits::Zero(), MemberFields) &&
          sortAndCheckMVFieldOverlap(MemberFields) &&
          llvm::all_of(MemberFields, [](const MVField &F) {
            return F.Kind == MVField::FieldKind::Int;
          });
      FC.UnionIntMemberCache[CanMemberTy] = MemberOK;
    }
    if (!MemberOK)
      return false;
  }
  // A zero-sized multi-member union (e.g. a C union of empty structs)
  // contributes no fields.
  if (Size.isZero())
    return true;
  if (Fields.size() >= MaxMVFlattenedFields)
    return false;
  // Push directly: the synthetic field covers the union's storage, so its
  // size need not be a power of two and its members may lie at any offsets
  // within it; the offset-alignment check does not apply.
  Fields.push_back({Offset, MVField::FieldKind::Int, Size});
  return true;
}

/// Flatten a struct or class at byte offset \p Offset to the flattened
/// fields of its non-virtual base subobjects and non-static data members,
/// each at its offset within the complete object.
static bool flattenMVStructFields(MVFlattenContext &FC, const RecordDecl *RD,
                                  CharUnits Offset,
                                  SmallVectorImpl<MVField> &Fields) {
  ASTContext &Ctx = FC.Ctx;
  const ASTRecordLayout &Layout = Ctx.getASTRecordLayout(RD);

  if (const auto *CXXRD = dyn_cast<CXXRecordDecl>(RD)) {
    if (CXXRD->getNumVBases() != 0)
      return false;
    for (const CXXBaseSpecifier &Base : CXXRD->bases()) {
      // An empty base contributes no fields and is not subject to the
      // flattening restrictions.
      if (isEmptyRecord(Ctx, Base.getType(), /*AllowArrays=*/true))
        continue;
      const CXXRecordDecl *BaseRD = Base.getType()->getAsCXXRecordDecl();
      if (!flattenMVFields(FC, Base.getType(),
                           Offset + Layout.getBaseClassOffset(BaseRD), Fields))
        return false;
    }
  }

  for (const FieldDecl *FD : RD->fields()) {
    if (FD->isBitField())
      return false;
    if (isEmptyNoUniqueAddressField(Ctx, FD))
      continue;
    CharUnits FieldOffset =
        Ctx.toCharUnitsFromBits(Layout.getFieldOffset(FD->getFieldIndex()));
    if (!flattenMVFields(FC, FD->getType(), Offset + FieldOffset, Fields))
      return false;
  }
  return true;
}

/// Compute the "flattened fields" of \p Ty at byte offset \p Offset for the
/// wasm-multivalue calling convention, appending them to \p Fields.
///
/// Returns false if flattening fails, in which case the type is classified
/// INDIRECT. Flattening fails for types that recursively contain bit-fields,
/// flexible array members, fields or 128-bit vectors at unnaturally aligned
/// offsets (e.g. because the layout was altered by __attribute__((packed)) or
/// #pragma pack), non-128-bit vectors (or 128-bit vectors with unsupported
/// lane types when simd128 is disabled), unions larger than 8 bytes or with
/// non-integer-flattening members, C++ classes with virtual bases, and any
/// scalar type without a defined classification (e.g. _Float16 or _Atomic).
static bool flattenMVFields(MVFlattenContext &FC, QualType Ty, CharUnits Offset,
                            SmallVectorImpl<MVField> &Fields) {
  ASTContext &Ctx = FC.Ctx;
  if (Fields.size() > MaxMVFlattenedFields)
    return false;

  // A _Complex type flattens as a struct with real and imaginary fields of
  // its corresponding floating-point type. Complex integer types have no
  // specified classification.
  if (const auto *CT = Ty->getAs<ComplexType>()) {
    QualType Elt = CT->getElementType();
    if (!Elt->isRealFloatingType())
      return false;
    CharUnits EltSize = Ctx.getTypeSizeInChars(Elt);
    return flattenMVFields(FC, Elt, Offset, Fields) &&
           flattenMVFields(FC, Elt, Offset + EltSize, Fields);
  }

  if (const auto *VT = Ty->getAs<VectorType>())
    return flattenMVVectorFields(FC, VT, Ty, Offset, Fields);

  // An array flattens to the flattened fields of its elements in index
  // order.
  if (const auto *AT = Ctx.getAsArrayType(Ty)) {
    const auto *CAT = dyn_cast<ConstantArrayType>(AT);
    if (!CAT)
      return false;
    QualType Elt = CAT->getElementType();
    uint64_t N = CAT->getZExtSize();
    SmallVector<MVField, 8> EltFields;
    if (!flattenMVFields(FC, Elt, N ? Offset : CharUnits::Zero(), EltFields))
      return false;
    if (EltFields.empty())
      return true;
    // Checking N by itself keeps the multiplication in the second comparison
    // from overflowing.
    if (N > MaxMVFlattenedFields ||
        Fields.size() + N * EltFields.size() > MaxMVFlattenedFields)
      return false;
    CharUnits EltSize = Ctx.getTypeSizeInChars(Elt);
    if (N != 0)
      Fields.append(EltFields.begin(), EltFields.end());
    for (uint64_t I = 1; I < N; ++I)
      if (!flattenMVFields(FC, Elt, Offset + EltSize * I, Fields))
        return false;
    return true;
  }

  if (const auto *RD = Ty->getAsRecordDecl()) {
    if (RD->hasFlexibleArrayMember())
      return false;
    CanQualType CanTy = Ctx.getCanonicalType(Ty);
    if (FC.ZeroFieldRecordCache.contains(CanTy))
      return true;
    size_t BeforeSize = Fields.size();
    bool OK = RD->isUnion() ? flattenMVUnionFields(FC, RD, Offset, Fields)
                            : flattenMVStructFields(FC, RD, Offset, Fields);
    if (OK && Fields.size() == BeforeSize)
      FC.ZeroFieldRecordCache.insert(CanTy);
    return OK;
  }

  CharUnits Size = Ctx.getTypeSizeInChars(Ty);

  if (Ty->isRealFloatingType()) {
    switch (Ty->castAs<BuiltinType>()->getKind()) {
    case BuiltinType::Float:
      return pushMVField(Fields, Offset, MVField::FieldKind::F32, Size);
    case BuiltinType::Double:
      return pushMVField(Fields, Offset, MVField::FieldKind::F64, Size);
    case BuiltinType::LongDouble:
    case BuiltinType::Float128: {
      // Treated as two consecutive 8-byte integer fields.
      CharUnits Eight = CharUnits::fromQuantity(8);
      return pushMVField(Fields, Offset, MVField::FieldKind::Int, Eight) &&
             pushMVField(Fields, Offset + Eight, MVField::FieldKind::Int,
                         Eight);
    }
    default:
      // _Float16, __bf16, and any other floating type have no specified
      // classification.
      return false;
    }
  }

  if (const auto *MPT = Ty->getAs<MemberPointerType>()) {
    // A pointer to a member function is classified as a struct of its
    // pointer and adjustment components; a pointer to a data member is a
    // single ptrdiff_t.
    if (MPT->isMemberFunctionPointer()) {
      CharUnits Half = Size / 2;
      return pushMVField(Fields, Offset, MVField::FieldKind::Int, Half) &&
             pushMVField(Fields, Offset + Half, MVField::FieldKind::Int, Half);
    }
    return pushMVField(Fields, Offset, MVField::FieldKind::Int, Size);
  }

  if (Ty->isIntegralOrEnumerationType() || Ty->isPointerType() ||
      Ty->isReferenceType() || Ty->isBlockPointerType() ||
      Ty->isNullPtrType()) {
    // A field wider than 64 bits (__int128_t and _BitInt(N) with N > 64) is
    // treated as two consecutive 8-byte integer fields.
    if (Size > CharUnits::fromQuantity(8)) {
      if (Size != CharUnits::fromQuantity(16))
        return false;
      CharUnits Eight = CharUnits::fromQuantity(8);
      return pushMVField(Fields, Offset, MVField::FieldKind::Int, Eight) &&
             pushMVField(Fields, Offset + Eight, MVField::FieldKind::Int,
                         Eight);
    }
    return pushMVField(Fields, Offset, MVField::FieldKind::Int, Size);
  }

  // _Float16/__bf16, atomics, WebAssembly reference types, and any other
  // unhandled type have no specified classification.
  return false;
}

/// Return the byte width of the WebAssembly value type \p Kind.
static CharUnits mvValueWidth(MVValue::ValueKind Kind) {
  switch (Kind) {
  case MVValue::ValueKind::I32:
  case MVValue::ValueKind::F32:
    return CharUnits::fromQuantity(4);
  case MVValue::ValueKind::I64:
  case MVValue::ValueKind::F64:
    return CharUnits::fromQuantity(8);
  case MVValue::ValueKind::V128:
    return CharUnits::fromQuantity(16);
  }
  llvm_unreachable("Unhandled MVValue::ValueKind");
}

/// Map flattened fields, which must be in offset order, onto a sequence of
/// WebAssembly values:
/// - f32/f64 fields become individual f32/f64 values,
/// - 128-bit vector fields become individual v128 values,
/// - integer fields of 4 bytes or more become individual i32 (4 bytes) or i64
///   (>4 bytes) values without sharing a unit with another field, and
/// - each maximal run of consecutive integer fields smaller than 4 bytes is
///   bit-packed into one or more i32 units based on in-memory offsets.
///
/// Returns std::nullopt, classifying the type INDIRECT, if a value's offset
/// lies within the bytes of the preceding value's type. Rejecting these
/// guarantees that every value of a classification can be loaded from and
/// stored to the object at its own offset without touching another value's
/// bytes.
static std::optional<MVClassification>
classifyMVFields(ArrayRef<MVField> Fields) {
  MVClassification Result;

  bool InUnit = false;
  CharUnits UnitBase;
  auto FlushUnit = [&] {
    if (!InUnit)
      return;
    Result.Values.push_back({UnitBase, MVValue::ValueKind::I32});
    ++Result.NumInt;
    InUnit = false;
  };

  for (const MVField &F : Fields) {
    if (F.Kind == MVField::FieldKind::F32 ||
        F.Kind == MVField::FieldKind::F64) {
      // Floating-point fields are never bit-packed together with other
      // fields; they also end the current run of integer fields.
      FlushUnit();
      Result.Values.push_back({F.Offset, F.Kind == MVField::FieldKind::F32
                                             ? MVValue::ValueKind::F32
                                             : MVValue::ValueKind::F64});
      ++Result.NumFP;
      continue;
    }
    if (F.Kind == MVField::FieldKind::V128) {
      FlushUnit();
      Result.Values.push_back({F.Offset, MVValue::ValueKind::V128, F.VecIRTy});
      ++Result.NumV128;
      continue;
    }
    if (F.Size >= CharUnits::fromQuantity(4)) {
      // An integer field of 4 bytes or more does not share a unit with another
      // field.
      FlushUnit();
      Result.Values.push_back({F.Offset, F.Size == CharUnits::fromQuantity(4)
                                             ? MVValue::ValueKind::I32
                                             : MVValue::ValueKind::I64});
      ++Result.NumInt;
      continue;
    }
    // Add the <4-byte integer field to the current i32 unit if it lies
    // entirely within the 4 bytes starting at the unit's base; otherwise begin
    // a new i32 unit based at the field's offset.
    CharUnits FieldEnd = F.Offset + F.Size;
    if (!InUnit || FieldEnd > UnitBase + CharUnits::fromQuantity(4)) {
      FlushUnit();
      InUnit = true;
      UnitBase = F.Offset;
    }
  }
  FlushUnit();

  for (auto [A, B] : llvm::zip(Result.Values, llvm::drop_begin(Result.Values)))
    if (B.Offset < A.Offset + mvValueWidth(A.Kind))
      return std::nullopt;

  return Result;
}

/// Build the coerce-and-expand lowering of a classification: a packed struct
/// whose non-padding elements each produce one WebAssembly value and sit at
/// that value's offset, so that each element is loaded from and stored to
/// the right bytes of the object. An integer unit whose 4/8-byte window
/// extends beyond the end of the object is narrowed to the bytes that
/// remain; the wasm value's bits beyond the unit's fields are unspecified,
/// and narrow integer arguments and returns are anyext'd by the backend.
static ABIArgInfo getMVCoerceAndExpand(ArrayRef<MVValue> Values,
                                       CharUnits ObjSize,
                                       llvm::LLVMContext &VMCtx,
                                       const llvm::DataLayout &DL) {
  SmallVector<llvm::Type *, 8> Elems, UnpaddedElems;
  CharUnits Cursor = CharUnits::Zero();
  for (const MVValue &V : Values) {
    // classifyMVFields rejected values whose offset lies within the bytes of
    // the preceding value's type, and an element's allocation size only
    // differs from its value type's width when the unit was narrowed at the
    // end of the object, where no further value can follow.
    assert(V.Offset >= Cursor && "overlapping values");
    if (V.Offset > Cursor)
      Elems.push_back(llvm::ArrayType::get(llvm::Type::getInt8Ty(VMCtx),
                                           (V.Offset - Cursor).getQuantity()));
    llvm::Type *ElemTy;
    switch (V.Kind) {
    case MVValue::ValueKind::F32:
      ElemTy = llvm::Type::getFloatTy(VMCtx);
      break;
    case MVValue::ValueKind::F64:
      ElemTy = llvm::Type::getDoubleTy(VMCtx);
      break;
    case MVValue::ValueKind::V128:
      assert(V.VecIRTy && "v128 value missing vector IR type");
      ElemTy = V.VecIRTy;
      break;
    case MVValue::ValueKind::I32:
    case MVValue::ValueKind::I64: {
      CharUnits Width = std::min(mvValueWidth(V.Kind), ObjSize - V.Offset);
      ElemTy = llvm::IntegerType::get(VMCtx, Width.getQuantity() * 8);
      break;
    }
    }
    Elems.push_back(ElemTy);
    UnpaddedElems.push_back(ElemTy);
    Cursor = V.Offset + CharUnits::fromQuantity(DL.getTypeAllocSize(ElemTy));
  }

  auto *CoerceTy = llvm::StructType::get(VMCtx, Elems, /*isPacked=*/true);
  llvm::Type *UnpaddedTy = UnpaddedElems.size() == 1
                               ? UnpaddedElems.front()
                               : llvm::StructType::get(VMCtx, UnpaddedElems);
  return ABIArgInfo::getCoerceAndExpand(CoerceTy, UnpaddedTy);
}

/// Classify an aggregate or vector type according to the wasm-multivalue
/// calling convention, in phases: flatten the type into its leaf fields, sort
/// and check for overlapping fields, map the fields onto a sequence of
/// WebAssembly values, apply the positional limits, and build the lowering. A
/// parameter needing more than 4 integer values, more than 4 combined
/// floating-point and v128 values, or more than 2 v128 values, and a result
/// needing more than 500 values, is passed indirectly.
ABIArgInfo WebAssemblyABIInfo::classifyMultivalueType(QualType Ty,
                                                      bool IsReturn) const {
  ASTContext &Ctx = getContext();
  unsigned AS = getDataLayout().getAllocaAddrSpace();
  bool HasSIMD128 = getTarget().hasFeature("simd128");

  MVFlattenContext FC{Ctx, getVMContext(), HasSIMD128, {}, {}};
  SmallVector<MVField, 16> Fields;
  if (!flattenMVFields(FC, Ty, CharUnits::Zero(), Fields))
    return getNaturalAlignIndirect(Ty, AS);

  // Aggregates that flatten to no fields (e.g. structs containing only empty
  // C++ classes) are classified as the empty sequence.
  if (Fields.empty())
    return ABIArgInfo::getIgnore();

  if (!sortAndCheckMVFieldOverlap(Fields))
    return getNaturalAlignIndirect(Ty, AS);

  std::optional<MVClassification> C = classifyMVFields(Fields);
  if (!C)
    return getNaturalAlignIndirect(Ty, AS);

  if (IsReturn ? C->Values.size() > MaxMVReturnValues
               : (C->NumInt > MaxMVParamIntValues ||
                  C->NumFP + C->NumV128 > MaxMVParamFPAndV128Values ||
                  C->NumV128 > MaxMVParamV128Values))
    return getNaturalAlignIndirect(Ty, AS);

  // A top-level 128-bit vector with a matching legal v128 IR type can be
  // passed/returned directly without an intermediate coercion temporary.
  if (Ty->isVectorType() && C->Values.size() == 1 &&
      C->Values[0].Kind == MVValue::ValueKind::V128 &&
      C->Values[0].VecIRTy == CGT.ConvertType(Ty))
    return ABIArgInfo::getDirect();

  return getMVCoerceAndExpand(C->Values, Ctx.getTypeSizeInChars(Ty),
                              getVMContext(), getDataLayout());
}

/// Classify argument of given type \p Ty. \p UseMultivalue selects the
/// wasm-multivalue calling convention's classification; it is false for
/// arguments in variadic positions, which always use the "C" convention's
/// buffer-based passing.
ABIArgInfo WebAssemblyABIInfo::classifyArgumentType(QualType Ty,
                                                    bool UseMultivalue) const {
  Ty = useFirstFieldIfTransparentUnion(Ty);

  if (isAggregateTypeForABI(Ty)) {
    // Records with non-trivial destructors/copy-constructors should not be
    // passed by value.
    if (auto RAA = getRecordArgABI(Ty, getCXXABI()))
      return getNaturalAlignIndirect(Ty, getDataLayout().getAllocaAddrSpace(),
                                     RAA == CGCXXABI::RAA_DirectInMemory);
    // Ignore empty structs/unions.
    if (isEmptyRecord(getContext(), Ty, true))
      return ABIArgInfo::getIgnore();
    if (UseMultivalue) {
      // Floating-point _Complex types (float, double, long double, __float128)
      // all fit within the parameter limits (2 f32, 2 f64, or 4 i64 values)
      // and must use getDirect() because CoerceAndExpand expects scalar or
      // aggregate RValues, not complex RValues. Other _Complex types (such as
      // complex integers or _Float16) fail to flatten and are passed
      // indirectly.
      if (const auto *CT = Ty->getAs<ComplexType>()) {
        QualType Elt = CT->getElementType();
        if (Elt->isSpecificBuiltinType(BuiltinType::Float) ||
            Elt->isSpecificBuiltinType(BuiltinType::Double) ||
            Elt->isSpecificBuiltinType(BuiltinType::LongDouble) ||
            Elt->isSpecificBuiltinType(BuiltinType::Float128))
          return ABIArgInfo::getDirect();
        return getNaturalAlignIndirect(Ty,
                                       getDataLayout().getAllocaAddrSpace());
      }
      return classifyMultivalueType(Ty, /*IsReturn=*/false);
    }
    // Lower single-element structs to just pass a regular value. TODO: We
    // could do reasonable-size multiple-element structs too, using getExpand(),
    // though watch out for things like bitfields.
    if (const Type *SeltTy = isSingleElementRecord(Ty, getContext()))
      return ABIArgInfo::getDirect(CGT.ConvertType(QualType(SeltTy, 0)));
    // For the experimental multivalue ABI, fully expand all other aggregates
    if (Kind == WebAssemblyABIKind::ExperimentalMV) {
      if (Ty->getAs<ComplexType>())
        return ABIArgInfo::getDirect();
      const auto *RD = Ty->getAsRecordDecl();
      if (RD) {
        bool HasBitField = false;
        for (auto *Field : RD->fields()) {
          if (Field->isBitField()) {
            HasBitField = true;
            break;
          }
        }
        if (!HasBitField)
          return ABIArgInfo::getExpand();
      }
    }
  }

  if (UseMultivalue && Ty->isVectorType())
    return classifyMultivalueType(Ty, /*IsReturn=*/false);

  // Otherwise just do the default thing.
  return defaultInfo.classifyArgumentType(Ty);
}

ABIArgInfo WebAssemblyABIInfo::classifyReturnType(QualType RetTy,
                                                  bool UseMultivalue) const {
  if (isAggregateTypeForABI(RetTy)) {
    // Records with non-trivial destructors/copy-constructors should not be
    // returned by value.
    if (!getRecordArgABI(RetTy, getCXXABI())) {
      // Ignore empty structs/unions.
      if (isEmptyRecord(getContext(), RetTy, true))
        return ABIArgInfo::getIgnore();
      if (UseMultivalue) {
        // See classifyArgumentType for the complex special case.
        if (const auto *CT = RetTy->getAs<ComplexType>()) {
          QualType Elt = CT->getElementType();
          if (Elt->isSpecificBuiltinType(BuiltinType::Float) ||
              Elt->isSpecificBuiltinType(BuiltinType::Double) ||
              Elt->isSpecificBuiltinType(BuiltinType::LongDouble) ||
              Elt->isSpecificBuiltinType(BuiltinType::Float128))
            return ABIArgInfo::getDirect();
          return getNaturalAlignIndirect(RetTy,
                                         getDataLayout().getAllocaAddrSpace());
        }
        return classifyMultivalueType(RetTy, /*IsReturn=*/true);
      }
      // Lower single-element structs to just return a regular value. TODO: We
      // could do reasonable-size multiple-element structs too, using
      // ABIArgInfo::getDirect().
      if (const Type *SeltTy = isSingleElementRecord(RetTy, getContext()))
        return ABIArgInfo::getDirect(CGT.ConvertType(QualType(SeltTy, 0)));
      // For the experimental multivalue ABI, return all other aggregates
      if (Kind == WebAssemblyABIKind::ExperimentalMV)
        return ABIArgInfo::getDirect();
    }
  }

  if (UseMultivalue && RetTy->isVectorType())
    return classifyMultivalueType(RetTy, /*IsReturn=*/true);

  // Otherwise just do the default thing.
  return defaultInfo.classifyReturnType(RetTy);
}

RValue WebAssemblyABIInfo::EmitVAArg(CodeGenFunction &CGF, Address VAListAddr,
                                     QualType Ty, AggValueSlot Slot) const {
  bool IsIndirect = isAggregateTypeForABI(Ty) &&
                    !isEmptyRecord(getContext(), Ty, true) &&
                    !isSingleElementRecord(Ty, getContext());
  return emitVoidPtrVAArg(CGF, VAListAddr, Ty, IsIndirect,
                          getContext().getTypeInfoInChars(Ty),
                          CharUnits::fromQuantity(4),
                          /*AllowHigherAlign=*/true, Slot);
}

std::unique_ptr<TargetCodeGenInfo>
CodeGen::createWebAssemblyTargetCodeGenInfo(CodeGenModule &CGM,
                                            WebAssemblyABIKind K) {
  return std::make_unique<WebAssemblyTargetCodeGenInfo>(CGM.getTypes(), K);
}
