#include <llvm/IR/Verifier.h>
#include "Target/index.h"
#include "IR/index.h"
#include "Util/index.h"
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/Support/CodeGen.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/ADT/STLExtras.h>
#include <llvm/ADT/SmallVector.h>
#include <llvm/IR/DataLayout.h>
#include <llvm/Support/Error.h>

void TargetMachine::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "TargetMachine", {
            InstanceMethod("createDataLayout", &TargetMachine::createDataLayout),
            InstanceMethod("emitToFile",       &TargetMachine::emitToFile),
            InstanceMethod("emitToBuffer",     &TargetMachine::emitToBuffer),
            InstanceMethod("dispose",          &TargetMachine::dispose)
    });
    DefineSymbolDispose(env, func);
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("TargetMachine", func);
}

Napi::Object TargetMachine::New(Napi::Env env, llvm::TargetMachine *machine) {
    return constructor.New({Napi::External<llvm::TargetMachine>::New(env, machine)});
}

bool TargetMachine::IsClassOf(const Napi::Value &value) {
    return value.IsNull() || value.As<Napi::Object>().InstanceOf(constructor.Value());
}

llvm::TargetMachine *TargetMachine::Extract(const Napi::Value &value) {
    if (value.IsNull()) {
        return nullptr;
    }
    return &Unwrap(value.As<Napi::Object>())->getLLVMPrimitive();
}

TargetMachine::TargetMachine(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (info.IsConstructCall() && info.Length() == 1 && info[0].IsExternal()) {
        auto external = info[0].As<Napi::External<llvm::TargetMachine>>();
        targetMachine.reset(external.Data());
        return;
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::TargetMachine::constructor);
}

Napi::Value TargetMachine::createDataLayout(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    auto *dataLayout = new llvm::DataLayout(getLLVMPrimitive().createDataLayout());
    return DataLayout::New(env, dataLayout);
}

static std::string withoutNonIntegral(llvm::StringRef layout, llvm::SmallVectorImpl<unsigned> &nonIntegral) {
    llvm::SmallVector<llvm::StringRef, 16> specs;
    layout.split(specs, '-', -1, false);
    std::string kept;
    for (llvm::StringRef spec : specs) {
        if (spec.consume_front("ni:")) {
            llvm::SmallVector<llvm::StringRef, 4> spaces;
            spec.split(spaces, ':', -1, false);
            for (llvm::StringRef space : spaces) {
                unsigned number = 0;
                if (!space.getAsInteger(10, number)) {
                    nonIntegral.push_back(number);
                }
            }
            continue;
        }
        if (!kept.empty()) {
            kept += '-';
        }
        kept += spec.str();
    }
    return kept;
}

static bool isEmittableDataLayout(const llvm::TargetMachine &targetMachine, const llvm::Module &module) {
    if (targetMachine.isCompatibleDataLayout(module.getDataLayout())) {
        return true;
    }
    llvm::SmallVector<unsigned, 4> moduleNonIntegral;
    llvm::SmallVector<unsigned, 4> targetNonIntegral;
    std::string moduleRest = withoutNonIntegral(module.getDataLayoutStr(), moduleNonIntegral);
    std::string targetRest = withoutNonIntegral(targetMachine.createDataLayout().getStringRepresentation(), targetNonIntegral);
    llvm::Expected<llvm::DataLayout> moduleLayout = llvm::DataLayout::parse(moduleRest);
    llvm::Expected<llvm::DataLayout> targetLayout = llvm::DataLayout::parse(targetRest);
    if (!moduleLayout || !targetLayout) {
        llvm::consumeError(moduleLayout.takeError());
        llvm::consumeError(targetLayout.takeError());
        return false;
    }
    if (!(*moduleLayout == *targetLayout)) {
        return false;
    }
    return llvm::all_of(targetNonIntegral, [&](unsigned space) { return llvm::is_contained(moduleNonIntegral, space); });
}

static void checkEmittable(Napi::Env env, const llvm::TargetMachine &targetMachine, const llvm::Module &module) {
    if (!isEmittableDataLayout(targetMachine, module)) {
        throw Napi::Error::New(env, "Module data layout \"" + module.getDataLayoutStr() +
                                    "\" does not match the target's \"" +
                                    targetMachine.createDataLayout().getStringRepresentation() +
                                    "\": call module.setDataLayout(targetMachine.createDataLayout()) first");
    }
    std::string problems;
    llvm::raw_string_ostream stream(problems);
    if (llvm::verifyModule(module, &stream)) {
        throw Napi::Error::New(env, "Module is not valid IR and cannot be compiled:\n" + problems);
    }
}

void TargetMachine::emitToFile(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() < 3 || !Module::IsClassOf(info[0]) || info[0].IsNull() || !info[1].IsString() || !info[2].IsNumber()) {
        throw Napi::TypeError::New(env, "emitToFile requires (Module, string, number)");
    }
    llvm::Module *module = Module::Extract(info[0]);
    checkEmittable(env, getLLVMPrimitive(), *module);
    std::string path = info[1].As<Napi::String>();
    auto fileType = static_cast<llvm::CodeGenFileType>(info[2].As<Napi::Number>().Uint32Value());

    std::error_code ec;
    llvm::raw_fd_ostream dest(path, ec, llvm::sys::fs::OF_None);
    if (ec) {
        throw Napi::Error::New(env, "Could not open file: " + ec.message());
    }

    llvm::legacy::PassManager pass;
    if (getLLVMPrimitive().addPassesToEmitFile(pass, dest, nullptr, fileType)) {
        throw Napi::Error::New(env, "Target machine can't emit a file of this type");
    }
    pass.run(*module);
    dest.flush();
}

Napi::Value TargetMachine::emitToBuffer(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() < 2 || !Module::IsClassOf(info[0]) || info[0].IsNull() || !info[1].IsNumber()) {
        throw Napi::TypeError::New(env, "emitToBuffer requires (Module, number)");
    }
    llvm::Module *module = Module::Extract(info[0]);
    checkEmittable(env, getLLVMPrimitive(), *module);
    auto fileType = static_cast<llvm::CodeGenFileType>(info[1].As<Napi::Number>().Uint32Value());

    llvm::SmallVector<char, 0> buffer;
    llvm::raw_svector_ostream dest(buffer);

    llvm::legacy::PassManager pass;
    if (getLLVMPrimitive().addPassesToEmitFile(pass, dest, nullptr, fileType)) {
        throw Napi::Error::New(env, "Target machine can't emit a file of this type");
    }
    pass.run(*module);

    return Napi::Buffer<char>::Copy(env, buffer.data(), buffer.size());
}

llvm::TargetMachine &TargetMachine::getLLVMPrimitive() {
    if (!targetMachine) {
        throw Napi::Error::New(Env(), ErrMsg::Class::TargetMachine::disposed);
    }
    return *targetMachine;
}

void TargetMachine::dispose(const Napi::CallbackInfo &info) {
    getLLVMPrimitive();
    targetMachine.reset();
}
