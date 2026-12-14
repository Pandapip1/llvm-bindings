#include <llvm/Bitcode/BitcodeReader.h>
#include <llvm/Bitcode/BitcodeWriter.h>
#include <llvm/ExecutionEngine/Orc/ExecutionUtils.h>
#include <llvm/ExecutionEngine/Orc/TargetProcess/TargetExecutionUtils.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/raw_ostream.h>

#include "ExecutionEngine/index.h"
#include "IR/index.h"
#include "Util/index.h"

void LLJIT::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "LLJIT", {
            InstanceMethod("getTargetTriple", &LLJIT::getTargetTriple),
            InstanceMethod("getDataLayoutStr", &LLJIT::getDataLayoutStr),
            InstanceMethod("addModule", &LLJIT::addModule),
            InstanceMethod("defineSymbol", &LLJIT::defineSymbol),
            InstanceMethod("lookup", &LLJIT::lookup),
            InstanceMethod("runAsMain", &LLJIT::runAsMain),
            InstanceMethod("runAsVoidFunction", &LLJIT::runAsVoidFunction),
            InstanceMethod("runAsIntFunction", &LLJIT::runAsIntFunction),
            InstanceMethod("dispose", &LLJIT::dispose)
    });
    DefineSymbolDispose(env, func);
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("LLJIT", func);
}

// Creates a JIT for the host process. Symbols that the JITed code does not define are looked up in the host
// process, so it can call into the C library and into anything else already loaded.
LLJIT::LLJIT(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (!info.IsConstructCall() || info.Length() != 0) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::constructor);
    }
    llvm::Expected<std::unique_ptr<llvm::orc::LLJIT>> created = llvm::orc::LLJITBuilder().create();
    if (!created) {
        throw Napi::Error::New(env, "LLJIT: " + llvm::toString(created.takeError()));
    }
    jit = std::move(*created);
    auto generator = llvm::orc::DynamicLibrarySearchGenerator::GetForCurrentProcess(jit->getDataLayout().getGlobalPrefix());
    if (!generator) {
        throw Napi::Error::New(env, "LLJIT: " + llvm::toString(generator.takeError()));
    }
    jit->getMainJITDylib().addGenerator(std::move(*generator));
}

llvm::orc::LLJIT &LLJIT::getLLVMPrimitive() {
    if (!jit) {
        throw Napi::Error::New(Env(), ErrMsg::Class::LLJIT::disposed);
    }
    return *jit;
}

Napi::Value LLJIT::getTargetTriple(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), getLLVMPrimitive().getTargetTriple().str());
}

Napi::Value LLJIT::getDataLayoutStr(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), getLLVMPrimitive().getDataLayout().getStringRepresentation());
}

// The JIT owns the modules it compiles together with their LLVMContext, so it compiles a copy of the module in a
// context of its own. The module stays usable from JavaScript.
void LLJIT::addModule(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 1 || !Module::IsClassOf(info[0]) || info[0].IsNull()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::addModule);
    }
    llvm::orc::LLJIT &engine = getLLVMPrimitive();
    llvm::SmallVector<char, 0> bitcode;
    llvm::raw_svector_ostream stream(bitcode);
    llvm::WriteBitcodeToFile(*Module::Extract(info[0]), stream);
    auto context = std::make_unique<llvm::LLVMContext>();
    llvm::Expected<std::unique_ptr<llvm::Module>> copy =
            llvm::parseBitcodeFile(llvm::MemoryBufferRef(llvm::StringRef(bitcode.data(), bitcode.size()), "<jit>"), *context);
    if (!copy) {
        throw Napi::Error::New(env, "LLJIT.addModule: " + llvm::toString(copy.takeError()));
    }
    if (llvm::Error error = engine.addIRModule(llvm::orc::ThreadSafeModule(std::move(*copy), llvm::orc::ThreadSafeContext(std::move(context))))) {
        throw Napi::Error::New(env, "LLJIT.addModule: " + llvm::toString(std::move(error)));
    }
}

void LLJIT::defineSymbol(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 2 || !info[0].IsString() || !info[1].IsBigInt()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::defineSymbol);
    }
    llvm::orc::LLJIT &engine = getLLVMPrimitive();
    bool lossless = false;
    uint64_t address = info[1].As<Napi::BigInt>().Uint64Value(&lossless);
    if (!lossless) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::defineSymbol);
    }
    llvm::orc::SymbolMap symbols;
    symbols[engine.mangleAndIntern(std::string(info[0].As<Napi::String>()))] =
            {llvm::orc::ExecutorAddr(address), llvm::JITSymbolFlags::Exported | llvm::JITSymbolFlags::Callable};
    if (llvm::Error error = engine.getMainJITDylib().define(llvm::orc::absoluteSymbols(std::move(symbols)))) {
        throw Napi::Error::New(env, "LLJIT.defineSymbol: " + llvm::toString(std::move(error)));
    }
}

llvm::orc::ExecutorAddr LLJIT::lookupAddress(Napi::Env env, const std::string &name) {
    llvm::Expected<llvm::orc::ExecutorAddr> address = getLLVMPrimitive().lookup(name);
    if (!address) {
        throw Napi::Error::New(env, "LLJIT.lookup: " + llvm::toString(address.takeError()));
    }
    return *address;
}

Napi::Value LLJIT::lookup(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 1 || !info[0].IsString()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::lookup);
    }
    return Napi::BigInt::New(env, lookupAddress(env, info[0].As<Napi::String>()).getValue());
}

Napi::Value LLJIT::runAsMain(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 2 || !info[0].IsString() || !info[1].IsArray()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::runAsMain);
    }
    auto argArray = info[1].As<Napi::Array>();
    std::vector<std::string> args;
    for (unsigned i = 0; i < argArray.Length(); ++i) {
        if (!argArray.Get(i).IsString()) {
            throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::runAsMain);
        }
        args.push_back(argArray.Get(i).As<Napi::String>());
    }
    const std::string &name = info[0].As<Napi::String>();
    auto *main = lookupAddress(env, name).toPtr<int (*)(int, char *[])>();
    return Napi::Number::New(env, llvm::orc::runAsMain(main, args, llvm::StringRef(name)));
}

Napi::Value LLJIT::runAsVoidFunction(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 1 || !info[0].IsString()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::runAsVoidFunction);
    }
    auto *function = lookupAddress(env, info[0].As<Napi::String>()).toPtr<int (*)()>();
    return Napi::Number::New(env, llvm::orc::runAsVoidFunction(function));
}

Napi::Value LLJIT::runAsIntFunction(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 2 || !info[0].IsString() || !info[1].IsNumber()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLJIT::runAsIntFunction);
    }
    auto *function = lookupAddress(env, info[0].As<Napi::String>()).toPtr<int (*)(int)>();
    return Napi::Number::New(env, llvm::orc::runAsIntFunction(function, info[1].As<Napi::Number>().Int32Value()));
}

void LLJIT::dispose(const Napi::CallbackInfo &info) {
    getLLVMPrimitive();
    jit.reset();
}
