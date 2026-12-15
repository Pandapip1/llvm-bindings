#pragma once

#include <memory>
#include <napi.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Metadata.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>

// Owns an llvm::Module and keeps its LLVMContext alive. Every JavaScript object that refers to the module
// or to something inside it shares this owner, so the module is freed only after the last of them is gone.
class ModuleOwner {
public:
    ModuleOwner(std::shared_ptr<llvm::LLVMContext> context, std::unique_ptr<llvm::Module> module);

    ~ModuleOwner();

    ModuleOwner(const ModuleOwner &) = delete;

    ModuleOwner &operator=(const ModuleOwner &) = delete;

    // Null once the module has been handed over to a Linker.
    llvm::Module *get() const;

    // Hands the module over to a Linker, which destroys it after linking.
    std::unique_ptr<llvm::Module> consume();

private:
    std::shared_ptr<llvm::LLVMContext> context;
    std::unique_ptr<llvm::Module> module;
};

std::shared_ptr<llvm::LLVMContext> CreateContextOwner();

std::shared_ptr<llvm::LLVMContext> FindContextOwner(Napi::Env env, llvm::LLVMContext *context);

std::shared_ptr<ModuleOwner> CreateModuleOwner(Napi::Env env, std::unique_ptr<llvm::Module> module);

std::shared_ptr<ModuleOwner> FindModuleOwner(Napi::Env env, llvm::Module *module);

// The module that holds `value`, or its LLVMContext when it is not inside a module.
std::shared_ptr<void> FindOwner(Napi::Env env, const llvm::Value *value);

// Keeps the owner of the wrapped LLVM object alive for as long as the JavaScript object lives.
Napi::Object KeepOwnerAlive(Napi::Object object, const llvm::Value *value);

Napi::Object KeepOwnerAlive(Napi::Object object, const llvm::Type *type);

Napi::Object KeepOwnerAlive(Napi::Object object, const llvm::Metadata *metadata);

// The number of LLVMContexts and Modules that the binding owns and has not freed.
size_t LiveContextCount();

size_t LiveModuleCount();

// Makes `using` declarations call the class's dispose method.
void DefineSymbolDispose(Napi::Env env, Napi::Function constructor);
