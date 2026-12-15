#include "IR/index.h"
#include "ADT/index.h"
#include "Util/index.h"

void MDBuilder::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "MDBuilder", {
            InstanceMethod("createBranchWeights", &MDBuilder::createBranchWeights),
            InstanceMethod("createRange", &MDBuilder::createRange),
            InstanceMethod("createTBAARoot", &MDBuilder::createTBAARoot),
            InstanceMethod("createTBAAScalarTypeNode", &MDBuilder::createTBAAScalarTypeNode),
            InstanceMethod("createTBAAStructTagNode", &MDBuilder::createTBAAStructTagNode)
    });
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("MDBuilder", func);
}

bool MDBuilder::IsClassOf(const Napi::Value &value) {
    return value.As<Napi::Object>().InstanceOf(constructor.Value());
}

MDBuilder::MDBuilder(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (info.IsConstructCall() && info.Length() == 1 && LLVMContext::IsClassOf(info[0])) {
        context = LLVMContext::ExtractOwner(info[0]);
        builder = std::make_unique<llvm::MDBuilder>(*context);
        return;
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::MDBuilder::constructor);
}

static bool isUint32(const Napi::Value &value) {
    if (!value.IsNumber()) {
        return false;
    }
    double number = value.As<Napi::Number>().DoubleValue();
    return number >= 0 && number <= UINT32_MAX && number == static_cast<double>(static_cast<uint32_t>(number));
}

Napi::Value MDBuilder::createBranchWeights(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() == 2 && isUint32(info[0]) && isUint32(info[1])) {
        uint32_t trueWeight = info[0].As<Napi::Number>().Uint32Value();
        uint32_t falseWeight = info[1].As<Napi::Number>().Uint32Value();
        return MDNode::New(env, builder->createBranchWeights(trueWeight, falseWeight));
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::MDBuilder::createBranchWeights);
}

Napi::Value MDBuilder::createRange(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() == 2 && APInt::IsClassOf(info[0]) && APInt::IsClassOf(info[1])) {
        llvm::APInt &lo = APInt::Extract(info[0]);
        llvm::APInt &hi = APInt::Extract(info[1]);
        if (lo.getBitWidth() == hi.getBitWidth() && lo != hi) {
            return MDNode::New(env, builder->createRange(lo, hi));
        }
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::MDBuilder::createRange);
}

Napi::Value MDBuilder::createTBAARoot(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() == 1 && info[0].IsString()) {
        return MDNode::New(env, builder->createTBAARoot(info[0].As<Napi::String>().Utf8Value()));
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::MDBuilder::createTBAARoot);
}

Napi::Value MDBuilder::createTBAAScalarTypeNode(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() == 2 && info[0].IsString() && MDNode::IsClassOf(info[1]) && !info[1].IsNull()) {
        return MDNode::New(env, builder->createTBAAScalarTypeNode(info[0].As<Napi::String>().Utf8Value(), MDNode::Extract(info[1])));
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::MDBuilder::createTBAAScalarTypeNode);
}

Napi::Value MDBuilder::createTBAAStructTagNode(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() == 3 && MDNode::IsClassOf(info[0]) && !info[0].IsNull() && MDNode::IsClassOf(info[1]) && !info[1].IsNull() && info[2].IsNumber()) {
        int64_t offset = info[2].As<Napi::Number>().Int64Value();
        if (offset >= 0) {
            return MDNode::New(env, builder->createTBAAStructTagNode(MDNode::Extract(info[0]), MDNode::Extract(info[1]), static_cast<uint64_t>(offset)));
        }
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::MDBuilder::createTBAAStructTagNode);
}
