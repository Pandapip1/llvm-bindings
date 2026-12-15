#pragma once

#include <napi.h>
#include <llvm/IR/Function.h>

class Function : public Napi::ObjectWrap<Function> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    static Napi::Object New(Napi::Env env, llvm::Function *function);

    static bool IsClassOf(const Napi::Value &value);

    static llvm::Function *Extract(const Napi::Value &value);

    explicit Function(const Napi::CallbackInfo &info);

    llvm::Function *getLLVMPrimitive();

private:
    llvm::Function *function = nullptr;

    static Napi::Value Create(const Napi::CallbackInfo &info);

    Napi::Value argSize(const Napi::CallbackInfo &info);

    Napi::Value getArg(const Napi::CallbackInfo &info);

    Napi::Value getReturnType(const Napi::CallbackInfo &info);

    void addBasicBlock(const Napi::CallbackInfo &info);

    Napi::Value getEntryBlock(const Napi::CallbackInfo &info);

    Napi::Value getExitBlock(const Napi::CallbackInfo &info);

    void insertAfter(const Napi::CallbackInfo &info);

    void deleteBody(const Napi::CallbackInfo &info);

    void removeFromParent(const Napi::CallbackInfo &info);

    void eraseFromParent(const Napi::CallbackInfo &info);

    Napi::Value useEmpty(const Napi::CallbackInfo &info);

    Napi::Value userEmpty(const Napi::CallbackInfo &info);

    Napi::Value getNumUses(const Napi::CallbackInfo &info);

    void removeDeadConstantUsers(const Napi::CallbackInfo &info);

    Napi::Value hasPersonalityFn(const Napi::CallbackInfo &info);

    void setPersonalityFn(const Napi::CallbackInfo &info);

    Napi::Value hasGC(const Napi::CallbackInfo &info);

    Napi::Value getGC(const Napi::CallbackInfo &info);

    void setGC(const Napi::CallbackInfo &info);

    void clearGC(const Napi::CallbackInfo &info);

    void setDoesNotThrow(const Napi::CallbackInfo &info);

    void setSubprogram(const Napi::CallbackInfo &info);

    Napi::Value getSubprogram(const Napi::CallbackInfo &info);

    Napi::Value getType(const Napi::CallbackInfo &info);

    Napi::Value getCallingConv(const Napi::CallbackInfo &info);

    void setCallingConv(const Napi::CallbackInfo &info);

    void addFnAttr(const Napi::CallbackInfo &info);

    void addParamAttr(const Napi::CallbackInfo &info);

    void addRetAttr(const Napi::CallbackInfo &info);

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
