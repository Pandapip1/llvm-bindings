#include "Linker/Linker.h"
#include "IR/index.h"
#include "Util/index.h"

void Linker::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "Linker", {
            InstanceMethod("linkInModule", &Linker::linkInModule),
            StaticMethod("linkModules", &Linker::linkModules),
    });
    constructor = Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("Linker", func);
}

Linker::Linker(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (info.IsConstructCall() && info.Length() == 1 && Module::IsClassOf(info[0])) {
        llvm::Module &module = *Module::Extract(info[0]);
        linker = new llvm::Linker(module);
        return;
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::Linker::constructor);
}

Napi::Value Linker::linkInModule(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() == 1 && Module::IsClassOf(info[0]) && !info[0].IsNull()) {
        bool failed = linker->linkInModule(Module::Consume(info[0]));
        return Napi::Boolean::New(env, failed);
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::Linker::linkInModule);
}

Napi::Value Linker::linkModules(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() == 2 && Module::IsClassOf(info[0]) && Module::IsClassOf(info[1]) && !info[0].IsNull() && !info[1].IsNull()) {
        llvm::Module &destModule = *Module::Extract(info[0]);
        bool failed = llvm::Linker::linkModules(destModule, Module::Consume(info[1]));
        return Napi::Boolean::New(env, failed);
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::Linker::linkModules);
}
