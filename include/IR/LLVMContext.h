#pragma once

#include <memory>
#include <napi.h>
#include <llvm/IR/LLVMContext.h>

class LLVMContext : public Napi::ObjectWrap<LLVMContext> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT;

    static void Init(Napi::Env env, Napi::Object &exports);

    static bool IsClassOf(const Napi::Value &value);

    static llvm::LLVMContext &Extract(const Napi::Value &value);

    explicit LLVMContext(const Napi::CallbackInfo &info);

    static std::shared_ptr<llvm::LLVMContext> ExtractOwner(const Napi::Value &value);

    llvm::LLVMContext &getLLVMPrimitive();

private:
    std::shared_ptr<llvm::LLVMContext> context;

    void dispose(const Napi::CallbackInfo &info);
};
