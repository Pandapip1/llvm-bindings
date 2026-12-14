#include "Target/index.h"
#include "Util/index.h"

void Triple::Init(Napi::Env env, Napi::Object &exports) {
    Napi::HandleScope scope(env);
    Napi::Function func = DefineClass(env, "Triple", {
            StaticMethod("normalize", &Triple::normalize),
            InstanceMethod("str", &Triple::str),
            InstanceMethod("getArch", &Triple::getArch),
            InstanceMethod("getVendor", &Triple::getVendor),
            InstanceMethod("getOS", &Triple::getOS),
            InstanceMethod("getEnvironment", &Triple::getEnvironment),
            InstanceMethod("getObjectFormat", &Triple::getObjectFormat),
            InstanceMethod("isArch64Bit", &Triple::predicate<&llvm::Triple::isArch64Bit>),
            InstanceMethod("isOSWindows", &Triple::predicate<&llvm::Triple::isOSWindows>),
            InstanceMethod("isOSDarwin", &Triple::predicate<&llvm::Triple::isOSDarwin>),
            InstanceMethod("isOSLinux", &Triple::predicate<&llvm::Triple::isOSLinux>),
            InstanceMethod("isOSBinFormatELF", &Triple::predicate<&llvm::Triple::isOSBinFormatELF>),
            InstanceMethod("isOSBinFormatMachO", &Triple::predicate<&llvm::Triple::isOSBinFormatMachO>),
            InstanceMethod("isOSBinFormatCOFF", &Triple::predicate<&llvm::Triple::isOSBinFormatCOFF>),
            InstanceMethod("isOSBinFormatWasm", &Triple::predicate<&llvm::Triple::isOSBinFormatWasm>)
    });
    constructor = Napi::Persistent(func);
    constructor.SuppressDestruct();
    exports.Set("Triple", func);
}

Triple::Triple(const Napi::CallbackInfo &info) : ObjectWrap(info) {
    Napi::Env env = info.Env();
    if (!info.IsConstructCall() || info.Length() != 1 || !info[0].IsString()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::Triple::constructor);
    }
    triple = std::make_unique<llvm::Triple>(std::string(info[0].As<Napi::String>()));
}

Napi::Value Triple::normalize(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 1 || !info[0].IsString()) {
        throw Napi::TypeError::New(env, ErrMsg::Class::Triple::normalize);
    }
    return Napi::String::New(env, llvm::Triple::normalize(std::string(info[0].As<Napi::String>())));
}

Napi::Value Triple::str(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), triple->str());
}

Napi::Value Triple::getArch(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::Triple::getArchTypeName(triple->getArch()).str());
}

Napi::Value Triple::getVendor(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::Triple::getVendorTypeName(triple->getVendor()).str());
}

Napi::Value Triple::getOS(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::Triple::getOSTypeName(triple->getOS()).str());
}

Napi::Value Triple::getEnvironment(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::Triple::getEnvironmentTypeName(triple->getEnvironment()).str());
}

Napi::Value Triple::getObjectFormat(const Napi::CallbackInfo &info) {
    return Napi::String::New(info.Env(), llvm::Triple::getObjectFormatTypeName(triple->getObjectFormat()).str());
}
