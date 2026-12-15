#pragma once

#include <napi.h>
#include "Util/LiveObjects.h"
#include <memory>
#include <llvm/IR/DIBuilder.h>
#include "Util/Ownership.h"

class DIBuilder : public Napi::ObjectWrap<DIBuilder> {
public:
    static inline Napi::FunctionReference constructor; // NOLINT

    static void Init(Napi::Env env, Napi::Object &exports);

    static Napi::Value New(Napi::Env env, llvm::DIBuilder *builder);

    static bool IsClassOf(const Napi::Value &value);

    static llvm::DIBuilder *Extract(const Napi::Value &value);

    explicit DIBuilder(const Napi::CallbackInfo &info);

    llvm::DIBuilder *getLLVMPrimitive();

private:
    std::shared_ptr<ModuleOwner> module;

    LiveObject<LiveKind::DIBuilder> live;

    std::unique_ptr<llvm::DIBuilder> builder;

    Napi::Value createFile(const Napi::CallbackInfo &info);

    Napi::Value createCompileUnit(const Napi::CallbackInfo &info);

    Napi::Value createFunction(const Napi::CallbackInfo &info);

    Napi::Value createLexicalBlock(const Napi::CallbackInfo &info);

    Napi::Value createBasicType(const Napi::CallbackInfo &info);

    Napi::Value getOrCreateTypeArray(const Napi::CallbackInfo &info);

    Napi::Value createSubroutineType(const Napi::CallbackInfo &info);

    Napi::Value createPointerType(const Napi::CallbackInfo &info);

    Napi::Value createMemberType(const Napi::CallbackInfo &info);

    Napi::Value createStructType(const Napi::CallbackInfo &info);

    Napi::Value createArrayType(const Napi::CallbackInfo &info);

    Napi::Value createExpression(const Napi::CallbackInfo &info);

    Napi::Value createParameterVariable(const Napi::CallbackInfo &info);

    Napi::Value createAutoVariable(const Napi::CallbackInfo &info);

    Napi::Value createGlobalVariableExpression(const Napi::CallbackInfo &info);

    Napi::Value insertDeclare(const Napi::CallbackInfo &info);

    Napi::Value insertDbgValueIntrinsic(const Napi::CallbackInfo &info);

    void finalizeSubprogram(const Napi::CallbackInfo &info);

    void finalize(const Napi::CallbackInfo &info);
};
