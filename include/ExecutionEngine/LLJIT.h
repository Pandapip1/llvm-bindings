#pragma once

#include <memory>
#include <napi.h>
#include "Util/LiveObjects.h"
#include <llvm/ExecutionEngine/Orc/LLJIT.h>

class LLJIT : public Napi::ObjectWrap<LLJIT> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    explicit LLJIT(const Napi::CallbackInfo &info);

private:
    LiveObject<LiveKind::LLJIT> live;

    std::unique_ptr<llvm::orc::LLJIT> jit;

    llvm::orc::LLJIT &getLLVMPrimitive();

    llvm::orc::ExecutorAddr lookupAddress(Napi::Env env, const std::string &name);

    Napi::Value getTargetTriple(const Napi::CallbackInfo &info);

    Napi::Value getDataLayoutStr(const Napi::CallbackInfo &info);

    void addModule(const Napi::CallbackInfo &info);

    void defineSymbol(const Napi::CallbackInfo &info);

    Napi::Value lookup(const Napi::CallbackInfo &info);

    Napi::Value runAsMain(const Napi::CallbackInfo &info);

    Napi::Value runAsVoidFunction(const Napi::CallbackInfo &info);

    Napi::Value runAsIntFunction(const Napi::CallbackInfo &info);

    void dispose(const Napi::CallbackInfo &info);
};
