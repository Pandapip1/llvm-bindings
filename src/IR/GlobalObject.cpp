#include "IR/index.h"
#include "Util/index.h"

void GlobalObject::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "GlobalObject", {
            InstanceMethod("getLinkage", &GlobalObject::getLinkage),
            InstanceMethod("setLinkage", &GlobalObject::setLinkage),
            InstanceMethod("getVisibility", &GlobalObject::getVisibility),
            InstanceMethod("setVisibility", &GlobalObject::setVisibility),
            InstanceMethod("isDSOLocal", &GlobalObject::isDSOLocal),
            InstanceMethod("setDSOLocal", &GlobalObject::setDSOLocal),
            InstanceMethod("getSection", &GlobalObject::getSection),
            InstanceMethod("setSection", &GlobalObject::setSection),
            InstanceMethod("setAlignment", &GlobalObject::setAlignment),
            InstanceMethod("getType", &GlobalObject::getType),
            InstanceMethod("getValueType", &GlobalObject::getValueType)
    });
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    Inherit(env, constructor.Value(), GlobalValue::constructor.Value());
    exports.Set("GlobalObject", func);
}

Napi::Object GlobalObject::New(Napi::Env env, llvm::GlobalObject *globalObject) {
    if (llvm::isa<llvm::Function>(globalObject)) {
        return Function::New(env, llvm::cast<llvm::Function>(globalObject));
    } else if (llvm::isa<llvm::GlobalVariable>(globalObject)) {
        return GlobalVariable::New(env, llvm::cast<llvm::GlobalVariable>(globalObject));
    }
    return KeepOwnerAlive(constructor.New({Napi::External<llvm::GlobalObject>::New(env, globalObject)}), globalObject);
}

bool GlobalObject::IsClassOf(const Napi::Value &value) {
    return value.IsNull() || value.As<Napi::Object>().InstanceOf(constructor.Value());
}

llvm::GlobalObject *GlobalObject::Extract(const Napi::Value &value) {
    if (value.IsNull()) {
        return nullptr;
    }
    return Unwrap(value.As<Napi::Object>())->getLLVMPrimitive();
}

GlobalObject::GlobalObject(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (!info.IsConstructCall() || info.Length() == 0 || !info[0].IsExternal()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::GlobalObject::constructor);
    }
    auto external = info[0].As<Napi::External<llvm::GlobalObject>>();
    globalObject = external.Data();
}

llvm::GlobalObject *GlobalObject::getLLVMPrimitive() {
    return globalObject;
}

Napi::Value GlobalObject::getType(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    llvm::PointerType *type = globalObject->getType();
    return PointerType::New(env, type);
}

Napi::Value GlobalObject::getValueType(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    llvm::Type *type = globalObject->getValueType();
    return Type::New(env, type);
}

Napi::Value GlobalObject::getSectionOf(const Napi::CallbackInfo &info, llvm::GlobalObject *globalObject) {
    return Napi::String::New(info.Env(), globalObject->getSection().str());
}

void GlobalObject::setSectionOf(const Napi::CallbackInfo &info, llvm::GlobalObject *globalObject) {
    if (info.Length() == 1 && info[0].IsString()) {
        globalObject->setSection(info[0].As<Napi::String>().Utf8Value());
        return;
    }
    throw Napi::TypeError::New(info.Env(), ErrMsg::Class::GlobalObject::setSection);
}

void GlobalObject::setAlignmentOf(const Napi::CallbackInfo &info, llvm::GlobalObject *globalObject) {
    if (info.Length() == 1 && info[0].IsNumber()) {
        int64_t alignment = info[0].As<Napi::Number>().Int64Value();
        if (alignment > 0 && llvm::isPowerOf2_64(static_cast<uint64_t>(alignment)) && static_cast<uint64_t>(alignment) <= llvm::Value::MaximumAlignment) {
            llvm::Align align(static_cast<uint64_t>(alignment));
            if (auto *variable = llvm::dyn_cast<llvm::GlobalVariable>(globalObject)) {
                variable->setAlignment(align);
                return;
            }
            if (auto *function = llvm::dyn_cast<llvm::Function>(globalObject)) {
                function->setAlignment(align);
                return;
            }
        }
    }
    throw Napi::TypeError::New(info.Env(), ErrMsg::Class::GlobalObject::setAlignment);
}

Napi::Value GlobalObject::getLinkage(const Napi::CallbackInfo &info) {
    return GlobalValue::getLinkageOf(info, globalObject);
}

void GlobalObject::setLinkage(const Napi::CallbackInfo &info) {
    GlobalValue::setLinkageOf(info, globalObject);
}

Napi::Value GlobalObject::getVisibility(const Napi::CallbackInfo &info) {
    return GlobalValue::getVisibilityOf(info, globalObject);
}

void GlobalObject::setVisibility(const Napi::CallbackInfo &info) {
    GlobalValue::setVisibilityOf(info, globalObject);
}

Napi::Value GlobalObject::isDSOLocal(const Napi::CallbackInfo &info) {
    return GlobalValue::isDSOLocalOf(info, globalObject);
}

void GlobalObject::setDSOLocal(const Napi::CallbackInfo &info) {
    GlobalValue::setDSOLocalOf(info, globalObject);
}

Napi::Value GlobalObject::getSection(const Napi::CallbackInfo &info) {
    return GlobalObject::getSectionOf(info, globalObject);
}

void GlobalObject::setSection(const Napi::CallbackInfo &info) {
    GlobalObject::setSectionOf(info, globalObject);
}

void GlobalObject::setAlignment(const Napi::CallbackInfo &info) {
    GlobalObject::setAlignmentOf(info, globalObject);
}
