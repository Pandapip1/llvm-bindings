#include <algorithm>
#include <string>
#include <vector>
#include <llvm/ADT/StringMap.h>
#include <llvm/TargetParser/Host.h>

#include "Support/index.h"

static Napi::Value getDefaultTargetTriple(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::sys::getDefaultTargetTriple());
}

static Napi::Value getProcessTriple(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::sys::getProcessTriple());
}

static Napi::Value getHostCPUName(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::sys::getHostCPUName().str());
}

// Same format as LLVMGetHostCPUFeatures: "+feature" or "-feature", comma separated, here sorted by name.
static Napi::Value getHostCPUFeatures(const Napi::CallbackInfo &info) {
    std::vector<std::string> features;
    for (const auto &feature : llvm::sys::getHostCPUFeatures()) {
        features.push_back((feature.second ? "+" : "-") + feature.first().str());
    }
    std::sort(features.begin(), features.end(), [](const std::string &a, const std::string &b) {
        return a.substr(1) < b.substr(1);
    });
    std::string joined;
    for (const std::string &feature : features) {
        if (!joined.empty()) {
            joined += ',';
        }
        joined += feature;
    }
    return Napi::String::New(info.Env(), joined);
}

void InitHost(Napi::Env env, Napi::Object &exports) {
    Napi::Object sysNS = Napi::Object::New(env);
    sysNS.Set("getDefaultTargetTriple", Napi::Function::New(env, getDefaultTargetTriple));
    sysNS.Set("getProcessTriple", Napi::Function::New(env, getProcessTriple));
    sysNS.Set("getHostCPUName", Napi::Function::New(env, getHostCPUName));
    sysNS.Set("getHostCPUFeatures", Napi::Function::New(env, getHostCPUFeatures));
    exports.Set("sys", sysNS);
}
