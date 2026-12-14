#include <algorithm>
#include "IR/index.h"
#include "Util/index.h"

void OperandBundleDef::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "OperandBundleDef", {
            InstanceMethod("getTag", &OperandBundleDef::getTag),
            InstanceMethod("input_size", &OperandBundleDef::input_size)
    });
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("OperandBundleDef", func);
}

bool OperandBundleDef::IsClassOf(const Napi::Value &value) {
    return value.IsObject() && value.As<Napi::Object>().InstanceOf(constructor.Value());
}

const llvm::OperandBundleDef &OperandBundleDef::Extract(const Napi::Value &value) {
    return *Unwrap(value.As<Napi::Object>())->bundle;
}

OperandBundleDef::OperandBundleDef(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (info.IsConstructCall() && info.Length() == 2 && info[0].IsString() && info[1].IsArray()) {
        std::vector<llvm::Value *> inputs;
        if (assembleArray<::Value>(info[1].As<Napi::Array>(), inputs) &&
            std::find(inputs.begin(), inputs.end(), nullptr) == inputs.end()) {
            bundle = std::make_unique<llvm::OperandBundleDef>(std::string(info[0].As<Napi::String>()), std::move(inputs));
            return;
        }
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::OperandBundleDef::constructor);
}

Napi::Value OperandBundleDef::getTag(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), bundle->getTag().str());
}

Napi::Value OperandBundleDef::input_size(const Napi::CallbackInfo &info) {
    return Napi::Number::New(info.Env(), static_cast<double>(bundle->input_size()));
}

bool assembleOperandBundles(Napi::Array sources, std::vector<llvm::OperandBundleDef> &bundles) {
    for (unsigned i = 0; i < sources.Length(); ++i) {
        if (!OperandBundleDef::IsClassOf(sources.Get(i))) {
            return false;
        }
        bundles.push_back(OperandBundleDef::Extract(sources.Get(i)));
    }
    return true;
}
