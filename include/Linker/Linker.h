#pragma once

#include <napi.h>
#include "Util/LiveObjects.h"
#include <memory>
#include <llvm/Linker/Linker.h>
#include "Util/Ownership.h"

class Linker : public Napi::ObjectWrap<Linker> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    explicit Linker(const Napi::CallbackInfo &info);

private:
    Napi::Value linkInModule(const Napi::CallbackInfo &info);

    static Napi::Value linkModules(const Napi::CallbackInfo &info);

    std::shared_ptr<ModuleOwner> destination;

    LiveObject<LiveKind::Linker> live;

    std::unique_ptr<llvm::Linker> linker;
};
