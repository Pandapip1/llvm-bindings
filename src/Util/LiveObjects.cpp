#include <array>
#include <atomic>

#include "Util/LiveObjects.h"
#include "Util/Ownership.h"

namespace {
    std::array<std::atomic<long>, static_cast<size_t>(LiveKind::Count)> &counts() {
        static auto *values = new std::array<std::atomic<long>, static_cast<size_t>(LiveKind::Count)>();
        return *values;
    }

    long count(LiveKind kind) {
        return counts()[static_cast<size_t>(kind)].load();
    }
}

void AddLive(LiveKind kind) {
    ++counts()[static_cast<size_t>(kind)];
}

void RemoveLive(LiveKind kind) {
    --counts()[static_cast<size_t>(kind)];
}

static Napi::Value getLiveObjectCounts(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    Napi::Object result = Napi::Object::New(env);
    result.Set("LLVMContext", Napi::Number::New(env, static_cast<double>(LiveContextCount())));
    result.Set("Module", Napi::Number::New(env, static_cast<double>(LiveModuleCount())));
    result.Set("handles", Napi::Number::New(env, static_cast<double>(count(LiveKind::Handle))));
    result.Set("IRBuilder", Napi::Number::New(env, static_cast<double>(count(LiveKind::IRBuilder))));
    result.Set("MDBuilder", Napi::Number::New(env, static_cast<double>(count(LiveKind::MDBuilder))));
    result.Set("DIBuilder", Napi::Number::New(env, static_cast<double>(count(LiveKind::DIBuilder))));
    result.Set("TargetMachine", Napi::Number::New(env, static_cast<double>(count(LiveKind::TargetMachine))));
    result.Set("Linker", Napi::Number::New(env, static_cast<double>(count(LiveKind::Linker))));
    result.Set("DataLayout", Napi::Number::New(env, static_cast<double>(count(LiveKind::DataLayout))));
    result.Set("DebugLoc", Napi::Number::New(env, static_cast<double>(count(LiveKind::DebugLoc))));
    result.Set("APInt", Napi::Number::New(env, static_cast<double>(count(LiveKind::APInt))));
    result.Set("APFloat", Napi::Number::New(env, static_cast<double>(count(LiveKind::APFloat))));
    result.Set("SMDiagnostic", Napi::Number::New(env, static_cast<double>(count(LiveKind::SMDiagnostic))));
    result.Set("DITypeRefArray", Napi::Number::New(env, static_cast<double>(count(LiveKind::DITypeRefArray))));
    result.Set("LLJIT", Napi::Number::New(env, static_cast<double>(count(LiveKind::LLJIT))));
    return result;
}

void InitLiveObjects(Napi::Env env, Napi::Object &exports) {
    exports.Set("getLiveObjectCounts", Napi::Function::New(env, getLiveObjectCounts));
}
