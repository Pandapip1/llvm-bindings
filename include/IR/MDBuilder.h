#pragma once

#include <memory>
#include <napi.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/MDBuilder.h>
#include "Util/LiveObjects.h"

class MDBuilder : public Napi::ObjectWrap<MDBuilder> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    static bool IsClassOf(const Napi::Value &value);

    explicit MDBuilder(const Napi::CallbackInfo &info);

private:
    std::shared_ptr<llvm::LLVMContext> context;

    LiveObject<LiveKind::MDBuilder> live;

    std::unique_ptr<llvm::MDBuilder> builder;

    Napi::Value createBranchWeights(const Napi::CallbackInfo &info);

    Napi::Value createRange(const Napi::CallbackInfo &info);

    Napi::Value createTBAARoot(const Napi::CallbackInfo &info);

    Napi::Value createTBAAScalarTypeNode(const Napi::CallbackInfo &info);

    Napi::Value createTBAAStructTagNode(const Napi::CallbackInfo &info);
};
