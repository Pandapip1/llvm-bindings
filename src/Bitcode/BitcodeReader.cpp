#include <llvm/Support/Error.h>
#include <llvm/Support/MemoryBufferRef.h>

#include "Bitcode/index.h"
#include "IR/index.h"
#include "Util/index.h"

static Napi::Value parseBitcodeFile(const Napi::CallbackInfo &info) {
    Napi::Env env = info.Env();
    if (info.Length() != 2 || !info[0].IsBuffer() || !LLVMContext::IsClassOf(info[1]) || info[1].IsNull()) {
        throw Napi::TypeError::New(env, ErrMsg::Function::parseBitcodeFile);
    }
    auto buffer = info[0].As<Napi::Buffer<char>>();
    llvm::LLVMContext &context = LLVMContext::Extract(info[1]);
    llvm::MemoryBufferRef bufferRef(llvm::StringRef(buffer.Data(), buffer.Length()), "<buffer>");
    llvm::Expected<std::unique_ptr<llvm::Module>> module = llvm::parseBitcodeFile(bufferRef, context);
    if (!module) {
        throw Napi::Error::New(env, "parseBitcodeFile: " + llvm::toString(module.takeError()));
    }
    return Module::New(env, CreateModuleOwner(env, std::move(*module)));
}

void InitBitcodeReader(Napi::Env env, Napi::Object &exports) {
    exports.Set("parseBitcodeFile", Napi::Function::New(env, parseBitcodeFile));
}
