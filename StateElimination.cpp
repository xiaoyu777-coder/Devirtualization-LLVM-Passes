#include "llvm/AsmParser/Parser.h"
#include "llvm/IR/CFG.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/InstIterator.h"
#include "llvm/IR/IntrinsicInst.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassInstrumentation.h"
#include "llvm/IR/PassManager.h"
#include "llvm/IR/Verifier.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Transforms/Utils/Cloning.h"
#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace llvm;
namespace
{
  [[noreturn]] void fail(const Twine &S)
  {
    errs() << "state-pass: " << S << '\n';
    std::exit(2);
  }
  struct Slot
  {
    uint64_t Offset, Bytes;
    Type *Ty;
  };

  // Merge overlapping aliases, including partial overlaps with different bases.
  // Adjacent fields remain separate. All representations use the same bytes.
  std::map<uint64_t, Slot> canonicalSlots(std::vector<Slot> Slots, LLVMContext &C,
                                          uint64_t StateSize)
  {
    std::sort(Slots.begin(), Slots.end(), [](const Slot &A, const Slot &B)
              { return A.Offset < B.Offset; });
    std::map<uint64_t, Slot> Out;
    for (const Slot &S : Slots)
    {
      if (!S.Bytes || S.Offset > StateSize || S.Bytes > StateSize - S.Offset)
        fail("out-of-bounds State slot");
      uint64_t Start = S.Offset, End = Start + S.Bytes;
      while (!Out.empty())
      {
        auto Last = std::prev(Out.end());
        if (Last->first + Last->second.Bytes <= Start)
          break;
        Start = Last->first;
        End = std::max(End, Last->first + Last->second.Bytes);
        Out.erase(Last);
      }
      if (End - Start > 512)
        fail("State slot exceeds 4096-bit ABI limit");
      Out[Start] = {Start, End - Start, IntegerType::get(C, (End - Start) * 8)};
    }
    return Out;
  }

  bool annotation(StringRef N)
  {
    return N == "__remill_flag_computation_zero" ||
           N == "__remill_flag_computation_sign" ||
           N == "__remill_flag_computation_carry" ||
           N == "__remill_flag_computation_overflow" ||
           N == "__remill_compare_sle" || N == "__remill_compare_slt" ||
           N == "__remill_compare_sge" || N == "__remill_compare_sgt" ||
           N == "__remill_compare_ule" || N == "__remill_compare_ult" ||
           N == "__remill_compare_uge" || N == "__remill_compare_ugt" ||
           N == "__remill_compare_eq" || N == "__remill_compare_neq";
  }
  bool undefinedInteger(CallInst *C)
  {
    StringRef N = C->getCalledFunction()->getName();
    if (!N.consume_front("__remill_undefined_"))
      return false;
    unsigned Bits;
    return !N.getAsInteger(10, Bits) && Bits && Bits <= 128 &&
           C->getType()->isIntegerTy(Bits) && C->arg_empty();
  }
  bool allowedIntrinsic(Intrinsic::ID ID)
  {
    switch (ID)
    {
    case Intrinsic::ctpop:
    case Intrinsic::ctlz:
    case Intrinsic::cttz:
    case Intrinsic::bswap:
    case Intrinsic::bitreverse:
    case Intrinsic::fshl:
    case Intrinsic::fshr:
    case Intrinsic::sadd_with_overflow:
    case Intrinsic::uadd_with_overflow:
    case Intrinsic::ssub_with_overflow:
    case Intrinsic::usub_with_overflow:
    case Intrinsic::smul_with_overflow:
    case Intrinsic::umul_with_overflow:
      return true;
    default:
      return false;
    }
  }
  bool cyclicCFG(Function &F)
  {
    std::map<BasicBlock *, unsigned> Color;
    std::function<bool(BasicBlock *)> DFS = [&](BasicBlock *B)
    {
      if (Color[B] == 1)
        return true;
      if (Color[B] == 2)
        return false;
      Color[B] = 1;
      for (auto *S : successors(B))
        if (DFS(S))
          return true;
      Color[B] = 2;
      return false;
    };
    return DFS(&F.getEntryBlock());
  }

  // Resolve pointer arithmetic relative to State, using the module's DataLayout.
  bool stateOffset(Value *V, Argument *State, const DataLayout &DL, uint64_t &Out)
  {
    if (V == State)
    {
      Out = 0;
      return true;
    }
    if (auto *G = dyn_cast<GetElementPtrInst>(V))
    {
      uint64_t Base;
      APInt Delta(DL.getIndexSizeInBits(G->getPointerAddressSpace()), 0);
      if (!stateOffset(G->getPointerOperand(), State, DL, Base) ||
          !G->accumulateConstantOffset(DL, Delta) || Delta.isNegative())
        return false;
      Out = Base + Delta.getZExtValue();
      return true;
    }
    if (auto *B = dyn_cast<BitCastInst>(V))
      return stateOffset(B->getOperand(0), State, DL, Out);
    return false;
  }

  class EraseStatePass : public PassInfoMixin<EraseStatePass>
  {
    std::string Source, Report, Prefix, Projection;

  public:
    EraseStatePass(std::string S, std::string R, std::string P, std::string O)
        : Source(S), Report(R), Prefix(P), Projection(O) {}
    PreservedAnalyses run(Module &M, ModuleAnalysisManager &)
    {
      Function *F = M.getFunction(Source);
      if (!F || F->isDeclaration() || F->arg_size() != 3)
        fail("expected a defined Remill function with (State*, PC, Memory*)");
      if (!F->use_empty())
        fail("source function has callers; cannot change its ABI");
      auto *State = F->getArg(0);
      const DataLayout &DL = M.getDataLayout();
      StructType *ST = nullptr;
      std::vector<Slot> ReadAccesses, WriteAccesses;
      std::map<std::string, uint64_t> Registers;
      std::set<Value *> StatePointers{State};
      std::vector<CallInst *> Boundary;
      uint64_t ProjectionOffset = UINT64_MAX;
      unsigned ProjectionBits = 64;
      auto Colon = Projection.find(':');
      if (Colon != std::string::npos)
      {
        if (StringRef(Projection).substr(Colon + 1).getAsInteger(10, ProjectionBits) ||
            !ProjectionBits || ProjectionBits % 8 || ProjectionBits > 4096)
          fail("projection must have a positive byte-sized width <= 4096 bits");
        Projection.resize(Colon);
      }
      std::vector<CallInst *> UndefinedCalls;

      for (Instruction &I : instructions(F))
      {
        if (auto *G = dyn_cast<GetElementPtrInst>(&I))
        {
          uint64_t Off;
          if (stateOffset(G, State, DL, Off))
          {
            StatePointers.insert(G);
            if (G->getPointerOperand() == State &&
                G->getSourceElementType()->isStructTy() &&
                G->getSourceElementType()->getStructName() == "struct.State")
              ST = cast<StructType>(G->getSourceElementType());
            if (G->hasName() && !G->getName().empty() &&
                G->getName().front() >= 'A' && G->getName().front() <= 'Z')
              Registers[G->getName().str()] = Off;
            if (G->getName() == Projection)
              ProjectionOffset = Off;
          }
        }
        else if (auto *B = dyn_cast<BitCastInst>(&I))
        {
          uint64_t Off;
          if (stateOffset(B, State, DL, Off))
            StatePointers.insert(B);
        }
        Value *P = nullptr;
        Type *Ty = nullptr;
        bool IsWrite = false;
        if (auto *L = dyn_cast<LoadInst>(&I))
        {
          if (L->isVolatile() || L->isAtomic())
            fail("volatile/atomic access is unsupported");
          P = L->getPointerOperand();
          Ty = L->getType();
        }
        else if (auto *S = dyn_cast<StoreInst>(&I))
        {
          if (S->isVolatile() || S->isAtomic())
            fail("volatile/atomic access is unsupported");
          P = S->getPointerOperand();
          Ty = S->getValueOperand()->getType();
          IsWrite = true;
        }
        uint64_t Off;
        if (P && stateOffset(P, State, DL, Off))
        {
          if (!Ty->isIntegerTy() && !Ty->isFloatingPointTy() &&
              !isa<FixedVectorType>(Ty))
            fail("unsupported State slot type");
          uint64_t Bytes = DL.getTypeStoreSize(Ty).getFixedValue();
          (IsWrite ? WriteAccesses : ReadAccesses).push_back({Off, Bytes, Ty});
        }
        else if (P)
        {
          // The original Remill prologue spills State, PC, Memory into local allocas.
          if (!isa<AllocaInst>(P))
            fail("non-State memory access is outside this pass contract");
        }
        if (auto *C = dyn_cast<CallInst>(&I))
        {
          auto *Callee = C->getCalledFunction();
          if (!Callee)
            fail("indirect call is unsupported");
          auto N = Callee->getName();
          if (N == "__remill_missing_block")
          {
            if (C->arg_size() != 3 || C->getArgOperand(0) != State)
              fail("unexpected fragment boundary");
            auto *Next = dyn_cast_or_null<ReturnInst>(C->getNextNode());
            if (!Next || Next->getReturnValue() != C)
              fail("missing_block must be immediately followed by its return");
            Boundary.push_back(C);
          }
          else if (annotation(N))
          {
            if (C->arg_empty() || !C->getType()->isIntegerTy(1) ||
                C->getArgOperand(0)->getType() != C->getType())
              fail("invalid flag intrinsic");
          }
          else if (undefinedInteger(C))
          {
            UndefinedCalls.push_back(C);
          }
          else if (!allowedIntrinsic(Callee->getIntrinsicID()))
          {
            fail("unsupported call: " + N);
          }
        }
      }
      if (!ST || ST->isOpaque() || Boundary.empty())
        fail("expected State layout and bounded exits");
      if (!UndefinedCalls.empty() && cyclicCFG(*F))
        fail("undefined intrinsic in cyclic CFG needs per-dynamic-execution modeling");
      std::set<BasicBlock *> ExitBlocks;
      for (auto *C : Boundary)
        ExitBlocks.insert(C->getParent());
      for (BasicBlock &BB : *F)
        if (isa<ReturnInst>(BB.getTerminator()) && !ExitBlocks.count(&BB))
          fail("every exit must use the explicit bounded-fragment boundary");
      uint64_t StateSize = DL.getTypeAllocSize(ST).getFixedValue();
      auto Writes = canonicalSlots(WriteAccesses, M.getContext(), StateSize);
      // A slot conditionally written on one path must preserve its initial bytes
      // on other paths, even if the original code never explicitly loads it.
      ReadAccesses.insert(ReadAccesses.end(), WriteAccesses.begin(), WriteAccesses.end());
      bool HasProjection = Projection != "-";
      if (HasProjection)
      {
        if (ProjectionOffset == UINT64_MAX)
          fail("projection register GEP not found: " + Projection);
        ReadAccesses.push_back({ProjectionOffset, ProjectionBits / 8,
                                IntegerType::get(M.getContext(), ProjectionBits)});
      }
      auto Reads = canonicalSlots(ReadAccesses, M.getContext(), StateSize);

      // Reject escapes. Only dead, direct local prologue spills are accepted.
      for (Value *P : StatePointers)
      {
        for (User *U : P->users())
        {
          if (auto *G = dyn_cast<GetElementPtrInst>(U))
          {
            if (!StatePointers.count(G))
              fail("nonconstant State GEP");
            continue;
          }
          if (auto *B = dyn_cast<BitCastInst>(U))
          {
            if (!StatePointers.count(B))
              fail("unsupported State cast");
            continue;
          }
          if (auto *L = dyn_cast<LoadInst>(U))
          {
            if (L->getPointerOperand() == P)
              continue;
          }
          if (auto *S = dyn_cast<StoreInst>(U))
          {
            if (S->getPointerOperand() == P && !S->getValueOperand()->getType()->isPointerTy())
              continue;
            if (S->getValueOperand() == P)
            {
              auto *A = dyn_cast<AllocaInst>(S->getPointerOperand());
              if (!A)
                fail("State escapes into memory");
              for (User *AU : A->users())
              {
                auto *AS = dyn_cast<StoreInst>(AU);
                if (!AS || AS->getPointerOperand() != A)
                  fail("State spill is read or escapes");
              }
              continue;
            }
          }
          if (auto *C = dyn_cast<CallInst>(U))
            if (std::find(Boundary.begin(), Boundary.end(), C) != Boundary.end())
              continue;
          fail("unsupported State pointer use");
        }
      }
      std::vector<Type *> Inputs;
      for (auto &[Off, S] : Reads)
        Inputs.push_back(S.Ty);
      Inputs.push_back(F->getArg(1)->getType());
      for (auto *C : UndefinedCalls)
        Inputs.push_back(C->getType());
      std::vector<Type *> Outputs;
      for (auto &[Off, S] : Writes)
        Outputs.push_back(S.Ty);
      auto *DeltaType = StructType::get(M.getContext(), Outputs);

      auto Build = [&](StringRef Name, bool Delta)
      {
        if (M.getNamedValue(Name))
          fail("output name already exists: " + Name);
        auto *FT = FunctionType::get(Delta ? static_cast<Type *>(DeltaType)
                                           : IntegerType::get(M.getContext(), ProjectionBits),
                                     Inputs, false);
        auto *Out = Function::Create(FT, GlobalValue::ExternalLinkage, Name, M);
        auto *Entry = BasicBlock::Create(M.getContext(), "state.adapter", Out);
        IRBuilder<> B(Entry);
        auto *Local = B.CreateAlloca(ST, nullptr, "local.state");
        Local->setAlignment(DL.getABITypeAlign(ST));
        auto Arg = Out->arg_begin();
        for (auto &[Off, S] : Reads)
        {
          Arg->setName("in_state_" + std::to_string(Off));
          auto *P = B.CreateConstGEP1_64(B.getInt8Ty(), Local, Off);
          B.CreateAlignedStore(&*Arg++, P, Align(1));
        }
        Arg->setName("initial_pc");
        Value *PC = &*Arg++;
        std::map<CallInst *, Value *> UndefInputs;
        unsigned U = 0;
        for (auto *C : UndefinedCalls)
        {
          Arg->setName("undefined_" + std::to_string(C->getType()->getIntegerBitWidth()) + "_" + std::to_string(U++));
          UndefInputs[C] = &*Arg++;
        }
        ValueToValueMapTy VM;
        VM[F->getArg(0)] = Local;
        VM[F->getArg(1)] = PC;
        // Guest memory is not touched and the only boundary returns the token.
        VM[F->getArg(2)] = ConstantPointerNull::get(cast<PointerType>(F->getArg(2)->getType()));
        SmallVector<ReturnInst *, 4> Returns;
        CloneFunctionInto(Out, F, VM, CloneFunctionChangeType::LocalChangesOnly, Returns);
        Out->setAttributes(AttributeList());
        Out->setCallingConv(CallingConv::C);
        Out->addFnAttr("remill.scalar", Delta ? "delta" : "projection");
        B.SetInsertPoint(Entry);
        B.CreateBr(cast<BasicBlock>(VM[&F->getEntryBlock()]));
        for (Instruction &I : instructions(F))
        {
          auto *C = dyn_cast<CallInst>(&I);
          if (!C)
            continue;
          auto *Copy = cast<CallInst>(VM[C]);
          auto N = C->getCalledFunction()->getName();
          if (N == "__remill_missing_block")
          {
            Copy->replaceAllUsesWith(Copy->getArgOperand(2));
            Copy->eraseFromParent();
          }
          else if (annotation(N))
          {
            // These are Remill semantic annotations: their first operand is the flag.
            Copy->replaceAllUsesWith(Copy->getArgOperand(0));
            Copy->eraseFromParent();
          }
          else if (undefinedInteger(C))
          {
            // Preserve nondeterminism explicitly; do not silently choose zero/poison.
            Copy->replaceAllUsesWith(UndefInputs[C]);
            Copy->eraseFromParent();
          }
        }
        for (ReturnInst *R : Returns)
        {
          B.SetInsertPoint(R);
          Value *Result = Delta ? static_cast<Value *>(PoisonValue::get(DeltaType)) : nullptr;
          unsigned Index = 0;
          if (!Delta)
          {
            auto *P = B.CreateConstGEP1_64(B.getInt8Ty(), Local, ProjectionOffset);
            Result = B.CreateAlignedLoad(IntegerType::get(M.getContext(), ProjectionBits), P, Align(1));
          }
          for (auto &[Off, S] : Writes)
          {
            if (Delta)
            {
              auto *P = B.CreateConstGEP1_64(B.getInt8Ty(), Local, Off);
              auto *V = B.CreateAlignedLoad(S.Ty, P, Align(1));
              Result = Delta ? B.CreateInsertValue(Result, V, Index) : V;
            }
            ++Index;
          }
          B.CreateRet(Result);
          R->eraseFromParent();
        }
        if (verifyFunction(*Out, &errs()))
          fail("generated invalid scalar function");
      };
      if (HasProjection)
        Build(Prefix, false);
      Build(Prefix + "_delta", true);
      if (!Report.empty())
      {
        std::error_code EC;
        raw_fd_ostream OS(Report, EC);
        if (EC)
          fail("cannot write layout report: " + EC.message());
        OS << "{\n  \"state_size\": " << StateSize
           << ",\n  \"rax_offset\": " << (Registers.count("RAX") ? std::to_string(Registers["RAX"]) : "null")
           << ",\n  \"prefix\": \"" << Prefix << "\",\n  \"inputs\": [\n";
        unsigned I = 0;
        for (auto &[Off, S] : Reads)
        {
          if (I++)
            OS << ",\n";
          OS << "    {\"offset\": " << Off << ", \"bits\": " << S.Bytes * 8 << "}";
        }
        OS << "\n  ],\n  \"registers\": {";
        I = 0;
        for (auto &[N, Off] : Registers)
        {
          if (I++)
            OS << ", ";
          OS << "\"" << N << "\": " << Off;
        }
        OS << "},\n  \"undefined_sites\": " << UndefinedCalls.size()
           << ",\n  \"boundary_count\": " << Boundary.size() << ",\n  \"writes\": [\n";
        I = 0;
        for (auto &[Off, S] : Writes)
        {
          if (I++)
            OS << ",\n";
          OS << "    {\"offset\": " << Off << ", \"bits\": "
             << S.Ty->getIntegerBitWidth() << "}";
        }
        OS << "\n  ]\n}\n";
      }
      F->eraseFromParent();
      return PreservedAnalyses::none();
    }
  };

  // Explicitly changes the exported scalar ABI after optimization. Never removes
  // an input merely because it is zero in one test: it must have no IR uses.
  class PruneDeadInputsPass : public PassInfoMixin<PruneDeadInputsPass>
  {
  public:
    PreservedAnalyses run(Module &M, ModuleAnalysisManager &)
    {
      std::vector<Function *> Targets;
      for (Function &F : M)
        if (F.hasFnAttribute("remill.scalar"))
          Targets.push_back(&F);
      for (Function *F : Targets)
      {
        if (!F || !F->use_empty())
          fail("expected an uncalled scalar output function");
        std::vector<Type *> Types;
        for (Argument &A : F->args())
          if (!A.use_empty())
            Types.push_back(A.getType());
        auto *N = Function::Create(FunctionType::get(F->getReturnType(), Types, false),
                                   F->getLinkage(), "new.scalar", M);
        ValueToValueMapTy VM;
        auto Next = N->arg_begin();
        for (Argument &A : F->args())
        {
          if (A.use_empty())
            VM[&A] = PoisonValue::get(A.getType());
          else
          {
            Next->setName(A.getName());
            VM[&A] = &*Next++;
          }
        }
        SmallVector<ReturnInst *, 4> Returns;
        CloneFunctionInto(N, F, VM, CloneFunctionChangeType::LocalChangesOnly, Returns);
        N->setAttributes(AttributeList());
        N->setCallingConv(CallingConv::C);
        N->addFnAttr("remill.scalar", F->getFnAttribute("remill.scalar").getValueAsString());
        N->takeName(F);
        F->eraseFromParent();
      }
      return PreservedAnalyses::none();
    }
  };
} // namespace

int main(int argc, char **argv)
{
  if (argc < 4 || argc > 8) // why? because my fuking remill is built with a different version of llvm.
  {
    errs() << "usage: state-pass (scalarize|prune) input.ll output.ll [source=sub_1000] [layout.json] [prefix=xor_eax_eax] [projection=RAX:64|-]\n";
    return 1;
  }
  LLVMContext C;
  SMDiagnostic D;
  auto M = parseAssemblyFile(argv[2], D, C);
  if (!M)
  {
    D.print(argv[0], errs());
    return 1;
  }
  if (verifyModule(*M, &errs()))
    return 1;
  ModuleAnalysisManager AM;
  AM.registerPass([]
                  { return PassInstrumentationAnalysis(); });
  ModulePassManager PM;
  StringRef Mode(argv[1]);
  if (Mode == "scalarize")
    PM.addPass(EraseStatePass(argc > 4 ? argv[4] : "sub_1000", argc > 5 ? argv[5] : "",
                              argc > 6 ? argv[6] : "xor_eax_eax", argc > 7 ? argv[7] : "RAX:64"));
  else if (Mode == "prune")
    PM.addPass(PruneDeadInputsPass());
  else
    fail("unknown mode");
  PM.run(*M, AM);
  // Remove unused annotation declarations and their State-bearing attributes.
  for (auto It = M->begin(); It != M->end();)
  {
    Function &F = *It++;
    if (F.isDeclaration() && F.use_empty())
      F.eraseFromParent();
  }
  if (verifyModule(*M, &errs()))
    return 1;
  std::error_code EC;
  raw_fd_ostream OS(argv[3], EC);
  if (EC)
    fail(EC.message());
  M->print(OS, nullptr);
  return 0;
}
