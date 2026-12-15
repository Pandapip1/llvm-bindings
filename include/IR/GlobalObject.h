#pragma once

#include <napi.h>
#include <llvm/IR/GlobalObject.h>

class GlobalObject : public Napi::ObjectWrap<GlobalObject> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    static Napi::Object New(Napi::Env env, llvm::GlobalObject *globalObject);

    static bool IsClassOf(const Napi::Value &value);

    static llvm::GlobalObject *Extract(const Napi::Value &value);

    static Napi::Value getSectionOf(const Napi::CallbackInfo &info, llvm::GlobalObject *globalObject);

    static void setSectionOf(const Napi::CallbackInfo &info, llvm::GlobalObject *globalObject);

    static void setAlignmentOf(const Napi::CallbackInfo &info, llvm::GlobalObject *globalObject);

    explicit GlobalObject(const Napi::CallbackInfo &info);

    llvm::GlobalObject *getLLVMPrimitive();

private:
    llvm::GlobalObject *globalObject = nullptr;

    Napi::Value getType(const Napi::CallbackInfo &info);

    Napi::Value getValueType(const Napi::CallbackInfo &info);

    Napi::Value getLinkage(const Napi::CallbackInfo &info);

    void setLinkage(const Napi::CallbackInfo &info);

    Napi::Value getVisibility(const Napi::CallbackInfo &info);

    void setVisibility(const Napi::CallbackInfo &info);

    Napi::Value isDSOLocal(const Napi::CallbackInfo &info);

    void setDSOLocal(const Napi::CallbackInfo &info);

    Napi::Value getSection(const Napi::CallbackInfo &info);

    void setSection(const Napi::CallbackInfo &info);

    void setAlignment(const Napi::CallbackInfo &info);
};
