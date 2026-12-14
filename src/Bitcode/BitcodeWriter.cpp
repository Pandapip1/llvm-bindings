#include <llvm/Support/raw_ostream.h>
#include <llvm/Support/FileSystem.h>

#include "Bitcode/index.h"
#include "IR/index.h"
#include "Util/index.h"

static void WriteBitcodeToFile(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() < 2 || !Module::IsClassOf(info[0]) || !info[1].IsString()) {
        throw Napi::TypeError::New(env, ErrMsg::Function::WriteBitcodeToFile);
    }
    llvm::Module *module = Module::Extract(info[0]);
    std::string fileName = info[1].As<Napi::String>();
    std::error_code errorCode;
    llvm::raw_fd_ostream byteCodeFile(fileName, errorCode);
    if (errorCode) {
        throw Napi::TypeError::New(env, errorCode.message() + ": " + fileName);
    }
    llvm::WriteBitcodeToFile(*module, byteCodeFile);
    byteCodeFile.flush();
    byteCodeFile.close();
}

static Napi::Value WriteBitcodeToBuffer(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 1 || !Module::IsClassOf(info[0]) || info[0].IsNull()) {
        throw Napi::TypeError::New(env, ErrMsg::Function::WriteBitcodeToBuffer);
    }
    llvm::Module *module = Module::Extract(info[0]);
    llvm::SmallVector<char, 0> buffer;
    llvm::raw_svector_ostream stream(buffer);
    llvm::WriteBitcodeToFile(*module, stream);
    return Napi::Buffer<char>::Copy(env, buffer.data(), buffer.size());
}

void InitBitcodeWriter(Napi::Env env, Napi::Object &exports) {
    exports.Set("WriteBitcodeToFile", Napi::Function::New(env, WriteBitcodeToFile));
    exports.Set("WriteBitcodeToBuffer", Napi::Function::New(env, WriteBitcodeToBuffer));
}
