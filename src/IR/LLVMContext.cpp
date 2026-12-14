#include "IR/index.h"
#include "Util/index.h"

void LLVMContext::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "LLVMContext", {
            InstanceMethod("dispose", &LLVMContext::dispose)
    });
    DefineSymbolDispose(env, func);
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("LLVMContext", func);
}

bool LLVMContext::IsClassOf(const Napi::Value &value) {
    return value.IsNull() || value.As<Napi::Object>().InstanceOf(constructor.Value());
}

llvm::LLVMContext &LLVMContext::Extract(const Napi::Value &value) {
    return Unwrap(value.As<Napi::Object>())->getLLVMPrimitive();
}

std::shared_ptr<llvm::LLVMContext> LLVMContext::ExtractOwner(const Napi::Value &value) {
    LLVMContext *wrapper = Unwrap(value.As<Napi::Object>());
    wrapper->getLLVMPrimitive();
    return wrapper->context;
}

LLVMContext::LLVMContext(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (!info.IsConstructCall()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::LLVMContext::constructor);
    }
    context = CreateContextOwner();
}

llvm::LLVMContext &LLVMContext::getLLVMPrimitive() {
    if (!context) {
        throw Napi::Error::New(Env(), ErrMsg::Class::LLVMContext::disposed);
    }
    return *context;
}

void LLVMContext::dispose(const Napi::CallbackInfo &info) {
    getLLVMPrimitive();
    context.reset();
}
