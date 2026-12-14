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
        destination = Module::ExtractOwner(info[0]);
        linker = std::make_unique<llvm::Linker>(*destination->get());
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
        std::shared_ptr<ModuleOwner> destination = Module::ExtractOwner(info[0]);
        bool failed = llvm::Linker::linkModules(*destination->get(), Module::Consume(info[1]));
        return Napi::Boolean::New(env, failed);
    }
    throw Napi::TypeError::New(env, ErrMsg::Class::Linker::linkModules);
}
