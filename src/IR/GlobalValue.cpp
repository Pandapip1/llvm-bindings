#include "IR/index.h"
#include "Util/index.h"

void GlobalValue::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Object linkageTypes = Napi::Object::New(env);
    linkageTypes.Set("ExternalLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::ExternalLinkage));
    linkageTypes.Set("AvailableExternallyLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::AvailableExternallyLinkage));
    linkageTypes.Set("LinkOnceAnyLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::LinkOnceAnyLinkage));
    linkageTypes.Set("LinkOnceODRLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::LinkOnceODRLinkage));
    linkageTypes.Set("WeakAnyLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::WeakAnyLinkage));
    linkageTypes.Set("WeakODRLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::WeakODRLinkage));
    linkageTypes.Set("AppendingLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::AppendingLinkage));
    linkageTypes.Set("InternalLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::InternalLinkage));
    linkageTypes.Set("PrivateLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::PrivateLinkage));
    linkageTypes.Set("ExternalWeakLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::ExternalWeakLinkage));
    linkageTypes.Set("CommonLinkage", Napi::Number::New(env, llvm::GlobalValue::LinkageTypes::CommonLinkage));
    Napi::Object visibilityTypes = Napi::Object::New(env);
    visibilityTypes.Set("DefaultVisibility", Napi::Number::New(env, llvm::GlobalValue::VisibilityTypes::DefaultVisibility));
    visibilityTypes.Set("HiddenVisibility", Napi::Number::New(env, llvm::GlobalValue::VisibilityTypes::HiddenVisibility));
    visibilityTypes.Set("ProtectedVisibility", Napi::Number::New(env, llvm::GlobalValue::VisibilityTypes::ProtectedVisibility));
    Napi::Function func = DefineClass(env, "GlobalValue", {
            InstanceMethod("getLinkage", &GlobalValue::getLinkage),
            InstanceMethod("setLinkage", &GlobalValue::setLinkage),
            InstanceMethod("getVisibility", &GlobalValue::getVisibility),
            InstanceMethod("setVisibility", &GlobalValue::setVisibility),
            InstanceMethod("isDSOLocal", &GlobalValue::isDSOLocal),
            InstanceMethod("setDSOLocal", &GlobalValue::setDSOLocal),
            StaticValue("LinkageTypes", linkageTypes),
            StaticValue("VisibilityTypes", visibilityTypes),
            InstanceMethod("getType", &GlobalValue::getType),
            InstanceMethod("getValueType", &GlobalValue::getValueType)
    });
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    Inherit(env, constructor.Value(), Constant::constructor.Value());
    exports.Set("GlobalValue", func);
}

Napi::Object GlobalValue::New(Napi::Env env, llvm::GlobalValue *globalValue) {
    if (llvm::isa<llvm::GlobalObject>(globalValue)) {
        return GlobalObject::New(env, llvm::cast<llvm::GlobalObject>(globalValue));
    }
    return KeepOwnerAlive(constructor.New({Napi::External<llvm::GlobalValue>::New(env, globalValue)}), globalValue);
}

bool GlobalValue::IsClassOf(const Napi::Value &value) {
    return value.IsNull() || value.As<Napi::Object>().InstanceOf(constructor.Value());
}

llvm::GlobalValue *GlobalValue::Extract(const Napi::Value &value) {
    if (value.IsNull()) {
        return nullptr;
    }
    return Unwrap(value.As<Napi::Object>())->getLLVMPrimitive();
}

GlobalValue::GlobalValue(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (!info.IsConstructCall() || info.Length() == 0 || !info[0].IsExternal()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::GlobalValue::constructor);
    }
    auto external = info[0].As<Napi::External<llvm::GlobalValue>>();
    globalValue = external.Data();
}

llvm::GlobalValue *GlobalValue::getLLVMPrimitive() {
    return globalValue;
}

Napi::Value GlobalValue::getType(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    llvm::PointerType *type = globalValue->getType();
    return PointerType::New(env, type);
}

Napi::Value GlobalValue::getValueType(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    llvm::Type *type = globalValue->getValueType();
    return Type::New(env, type);
}

Napi::Value GlobalValue::getLinkageOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue) {
    return Napi::Number::New(info.Env(), globalValue->getLinkage());
}

void GlobalValue::setLinkageOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue) {
    if (info.Length() == 1 && info[0].IsNumber()) {
        unsigned linkage = info[0].As<Napi::Number>().Uint32Value();
        if (linkage <= llvm::GlobalValue::LinkageTypes::CommonLinkage) {
            globalValue->setLinkage(static_cast<llvm::GlobalValue::LinkageTypes>(linkage));
            return;
        }
    }
    throw Napi::TypeError::New(info.Env(), ErrMsg::Class::GlobalValue::setLinkage);
}

Napi::Value GlobalValue::getVisibilityOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue) {
    return Napi::Number::New(info.Env(), globalValue->getVisibility());
}

void GlobalValue::setVisibilityOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue) {
    if (info.Length() == 1 && info[0].IsNumber()) {
        unsigned visibility = info[0].As<Napi::Number>().Uint32Value();
        if (visibility <= llvm::GlobalValue::VisibilityTypes::ProtectedVisibility
            && (visibility == llvm::GlobalValue::VisibilityTypes::DefaultVisibility || !globalValue->hasLocalLinkage())) {
            globalValue->setVisibility(static_cast<llvm::GlobalValue::VisibilityTypes>(visibility));
            return;
        }
    }
    throw Napi::TypeError::New(info.Env(), ErrMsg::Class::GlobalValue::setVisibility);
}

Napi::Value GlobalValue::isDSOLocalOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue) {
    return Napi::Boolean::New(info.Env(), globalValue->isDSOLocal());
}

void GlobalValue::setDSOLocalOf(const Napi::CallbackInfo &info, llvm::GlobalValue *globalValue) {
    if (info.Length() == 1 && info[0].IsBoolean()) {
        bool local = info[0].As<Napi::Boolean>();
        if (local || (!globalValue->hasLocalLinkage() && globalValue->hasDefaultVisibility())) {
            globalValue->setDSOLocal(local);
            return;
        }
    }
    throw Napi::TypeError::New(info.Env(), ErrMsg::Class::GlobalValue::setDSOLocal);
}

Napi::Value GlobalValue::getLinkage(const Napi::CallbackInfo &info) {
    return GlobalValue::getLinkageOf(info, globalValue);
}

void GlobalValue::setLinkage(const Napi::CallbackInfo &info) {
    GlobalValue::setLinkageOf(info, globalValue);
}

Napi::Value GlobalValue::getVisibility(const Napi::CallbackInfo &info) {
    return GlobalValue::getVisibilityOf(info, globalValue);
}

void GlobalValue::setVisibility(const Napi::CallbackInfo &info) {
    GlobalValue::setVisibilityOf(info, globalValue);
}

Napi::Value GlobalValue::isDSOLocal(const Napi::CallbackInfo &info) {
    return GlobalValue::isDSOLocalOf(info, globalValue);
}

void GlobalValue::setDSOLocal(const Napi::CallbackInfo &info) {
    GlobalValue::setDSOLocalOf(info, globalValue);
}
