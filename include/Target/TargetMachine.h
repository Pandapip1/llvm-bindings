#pragma once

#include <memory>
#include <napi.h>
#include "Util/LiveObjects.h"
#include <llvm/Target/TargetMachine.h>

class TargetMachine : public Napi::ObjectWrap<TargetMachine> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    static Napi::Object New(Napi::Env env, llvm::TargetMachine *machine);

    static bool IsClassOf(const Napi::Value &value);

    static llvm::TargetMachine *Extract(const Napi::Value &value);

    explicit TargetMachine(const Napi::CallbackInfo &info);

private:
    LiveObject<LiveKind::TargetMachine> live;

    std::unique_ptr<llvm::TargetMachine> targetMachine;

    llvm::TargetMachine &getLLVMPrimitive();

    void dispose(const Napi::CallbackInfo &info);

    Napi::Value createDataLayout(const Napi::CallbackInfo &info);

    void emitToFile(const Napi::CallbackInfo &info);

    Napi::Value emitToBuffer(const Napi::CallbackInfo &info);
};
