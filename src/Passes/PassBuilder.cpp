#include <llvm/IR/PassManager.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/Error.h>

#include "Passes/index.h"
#include "IR/index.h"
#include "Target/index.h"
#include "Util/index.h"

// Runs a textual pass pipeline such as "default<O2>" or "function(sroa,instcombine)", like `opt -passes=...`.
static void runPasses(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    unsigned argsLen = info.Length();
    if ((argsLen != 2 && argsLen != 3) || !Module::IsClassOf(info[0]) || info[0].IsNull() || !info[1].IsString() ||
        argsLen == 3 && !TargetMachine::IsClassOf(info[2])) {
        throw Napi::TypeError::New(env, ErrMsg::Function::runPasses);
    }
    llvm::Module *module = Module::Extract(info[0]);
    const std::string &passes = info[1].As<Napi::String>();
    llvm::TargetMachine *targetMachine = argsLen == 3 ? TargetMachine::Extract(info[2]) : nullptr;

    llvm::LoopAnalysisManager LAM;
    llvm::FunctionAnalysisManager FAM;
    llvm::CGSCCAnalysisManager CGAM;
    llvm::ModuleAnalysisManager MAM;
    llvm::PassBuilder PB(targetMachine);
    PB.registerModuleAnalyses(MAM);
    PB.registerCGSCCAnalyses(CGAM);
    PB.registerFunctionAnalyses(FAM);
    PB.registerLoopAnalyses(LAM);
    PB.crossRegisterProxies(LAM, FAM, CGAM, MAM);

    llvm::ModulePassManager MPM;
    if (llvm::Error error = PB.parsePassPipeline(MPM, passes)) {
        throw Napi::Error::New(env, "runPasses: " + llvm::toString(std::move(error)));
    }
    std::string problems;
    llvm::raw_string_ostream stream(problems);
    if (llvm::verifyModule(*module, &stream)) {
        throw Napi::Error::New(env, "runPasses: the module is not valid IR:\n" + problems);
    }
    MPM.run(*module, MAM);
}

void InitPassBuilder(Napi::Env env, Napi::Object &exports) {
    exports.Set("runPasses", Napi::Function::New(env, runPasses));
}
