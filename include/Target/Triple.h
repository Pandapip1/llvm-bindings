#pragma once

#include <memory>
#include <napi.h>
#include <llvm/TargetParser/Triple.h>

class Triple : public Napi::ObjectWrap<Triple> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    explicit Triple(const Napi::CallbackInfo &info);

private:
    std::unique_ptr<llvm::Triple> triple;

    static Napi::Value normalize(const Napi::CallbackInfo &info);

    Napi::Value str(const Napi::CallbackInfo &info);

    Napi::Value getArch(const Napi::CallbackInfo &info);

    Napi::Value getVendor(const Napi::CallbackInfo &info);

    Napi::Value getOS(const Napi::CallbackInfo &info);

    Napi::Value getEnvironment(const Napi::CallbackInfo &info);

    Napi::Value getObjectFormat(const Napi::CallbackInfo &info);

    template<bool (llvm::Triple::*method)() const>
    Napi::Value predicate(const Napi::CallbackInfo &info) {
        return Napi::Boolean::New(info.Env(), (triple.get()->*method)());
    }
};
