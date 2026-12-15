#pragma once

#include <napi.h>
#include <llvm/IR/GlobalValue.h>

class GlobalValue : public Napi::ObjectWrap<GlobalValue> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    static Napi::Object New(Napi::Env env, llvm::GlobalValue *globalValue);

    static bool IsClassOf(const Napi::Value &value);

    static llvm::GlobalValue *Extract(const Napi::Value &value);

    static Napi::Value getLinkageOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue);

    static void setLinkageOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue);

    static Napi::Value getVisibilityOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue);

    static void setVisibilityOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue);

    static Napi::Value isDSOLocalOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue);

    static void setDSOLocalOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue);

    explicit GlobalValue(const Napi::CallbackInfo &info);

    llvm::GlobalValue *getLLVMPrimitive();

private:
    llvm::GlobalValue *globalValue = nullptr;

    Napi::Value getType(const Napi::CallbackInfo &info);

    Napi::Value getValueType(const Napi::CallbackInfo &info);

    Napi::Value getLinkage(const Napi::CallbackInfo &info);

    void setLinkage(const Napi::CallbackInfo &info);

    Napi::Value getVisibility(const Napi::CallbackInfo &info);

    void setVisibility(const Napi::CallbackInfo &info);

    Napi::Value isDSOLocal(const Napi::CallbackInfo &info);

    void setDSOLocal(const Napi::CallbackInfo &info);
};
