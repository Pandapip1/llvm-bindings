#pragma once

#include <memory>
#include <vector>
#include <napi.h>
#include <llvm/IR/InstrTypes.h>

class OperandBundleDef : public Napi::ObjectWrap<OperandBundleDef> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    static bool IsClassOf(const Napi::Value &value);

    static const llvm::OperandBundleDef &Extract(const Napi::Value &value);

    explicit OperandBundleDef(const Napi::CallbackInfo &info);

private:
    std::unique_ptr<llvm::OperandBundleDef> bundle;

    Napi::Value getTag(const Napi::CallbackInfo &info);

    Napi::Value input_size(const Napi::CallbackInfo &info);
};

// Fills `bundles` from a JavaScript array of OperandBundleDef objects. Returns false if an element is not one.
bool assembleOperandBundles(Napi::Array sources, std::vector<llvm::OperandBundleDef> &bundles);
