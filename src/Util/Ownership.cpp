#include "Util/Ownership.h"
#include "Util/LiveObjects.h"
#include <mutex>
#include <unordered_map>
#include <llvm/IR/Argument.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalValue.h>
#include <llvm/IR/Instruction.h>

namespace {
    // Allocated once and never destroyed: finalizers can still run while static objects are torn down.
    std::mutex &registryMutex() {
        static auto *mutex = new std::mutex();
        return *mutex;
    }

    std::unordered_map<const llvm::LLVMContext *, std::weak_ptr<llvm::LLVMContext>> &contextRegistry() {
        static auto *registry = new std::unordered_map<const llvm::LLVMContext *, std::weak_ptr<llvm::LLVMContext>>();
        return *registry;
    }

    std::unordered_map<const llvm::Module *, std::weak_ptr<ModuleOwner>> &moduleRegistry() {
        static auto *registry = new std::unordered_map<const llvm::Module *, std::weak_ptr<ModuleOwner>>();
        return *registry;
    }

    void unregisterModule(const llvm::Module *module) {
        std::lock_guard<std::mutex> lock(registryMutex());
        moduleRegistry().erase(module);
    }

    const llvm::Module *parentModule(const llvm::Value *value) {
        if (const auto *global = llvm::dyn_cast<llvm::GlobalValue>(value)) {
            return global->getParent();
        }
        if (const auto *inst = llvm::dyn_cast<llvm::Instruction>(value)) {
            return inst->getModule();
        }
        if (const auto *block = llvm::dyn_cast<llvm::BasicBlock>(value)) {
            return block->getModule();
        }
        if (const auto *argument = llvm::dyn_cast<llvm::Argument>(value)) {
            const llvm::Function *function = argument->getParent();
            return function ? function->getParent() : nullptr;
        }
        return nullptr;
    }

    void releaseOwner(Napi::BasicEnv, std::shared_ptr<void> *owner) {
        delete owner;
        RemoveLive(LiveKind::Handle);
    }

    Napi::Object keepAlive(Napi::Object object, std::shared_ptr<void> owner) {
        AddLive(LiveKind::Handle);
        object.AddFinalizer(releaseOwner, new std::shared_ptr<void>(std::move(owner)));
        return object;
    }
}

ModuleOwner::ModuleOwner(std::shared_ptr<llvm::LLVMContext> context, std::unique_ptr<llvm::Module> module)
        : context(std::move(context)), module(std::move(module)) {}

ModuleOwner::~ModuleOwner() {
    if (module) {
        unregisterModule(module.get());
    }
}

llvm::Module *ModuleOwner::get() const {
    return module.get();
}

std::unique_ptr<llvm::Module> ModuleOwner::consume() {
    unregisterModule(module.get());
    return std::move(module);
}

std::shared_ptr<llvm::LLVMContext> CreateContextOwner() {
    std::shared_ptr<llvm::LLVMContext> owner(new llvm::LLVMContext(), [](llvm::LLVMContext *context) {
        {
            std::lock_guard<std::mutex> lock(registryMutex());
            contextRegistry().erase(context);
        }
        delete context;
    });
    std::lock_guard<std::mutex> lock(registryMutex());
    contextRegistry()[owner.get()] = owner;
    return owner;
}

std::shared_ptr<llvm::LLVMContext> FindContextOwner(Napi::Env env, llvm::LLVMContext *context) {
    std::shared_ptr<llvm::LLVMContext> owner;
    {
        std::lock_guard<std::mutex> lock(registryMutex());
        auto found = contextRegistry().find(context);
        if (found != contextRegistry().end()) {
            owner = found->second.lock();
        }
    }
    if (!owner) {
        throw Napi::Error::New(env, "LLVMContext is not owned by llvm-bindings");
    }
    return owner;
}

std::shared_ptr<ModuleOwner> CreateModuleOwner(Napi::Env env, std::unique_ptr<llvm::Module> module) {
    std::shared_ptr<llvm::LLVMContext> context = FindContextOwner(env, &module->getContext());
    const llvm::Module *key = module.get();
    auto owner = std::make_shared<ModuleOwner>(std::move(context), std::move(module));
    std::lock_guard<std::mutex> lock(registryMutex());
    moduleRegistry()[key] = owner;
    return owner;
}

std::shared_ptr<ModuleOwner> FindModuleOwner(Napi::Env env, llvm::Module *module) {
    std::shared_ptr<ModuleOwner> owner;
    {
        std::lock_guard<std::mutex> lock(registryMutex());
        auto found = moduleRegistry().find(module);
        if (found != moduleRegistry().end()) {
            owner = found->second.lock();
        }
    }
    if (!owner) {
        throw Napi::Error::New(env, "Module is not owned by llvm-bindings");
    }
    return owner;
}

std::shared_ptr<void> FindOwner(Napi::Env env, const llvm::Value *value) {
    if (const llvm::Module *module = parentModule(value)) {
        return FindModuleOwner(env, const_cast<llvm::Module *>(module));
    }
    return FindContextOwner(env, &value->getContext());
}

Napi::Object KeepOwnerAlive(Napi::Object object, const llvm::Value *value) {
    if (value == nullptr) {
        return object;
    }
    return keepAlive(object, FindOwner(object.Env(), value));
}

Napi::Object KeepOwnerAlive(Napi::Object object, const llvm::Type *type) {
    if (type == nullptr) {
        return object;
    }
    return keepAlive(object, FindContextOwner(object.Env(), &type->getContext()));
}

Napi::Object KeepOwnerAlive(Napi::Object object, const llvm::Metadata *metadata) {
    if (metadata == nullptr) {
        return object;
    }
    if (const auto *node = llvm::dyn_cast<llvm::MDNode>(metadata)) {
        return keepAlive(object, FindContextOwner(object.Env(), &node->getContext()));
    }
    if (const auto *valueAsMetadata = llvm::dyn_cast<llvm::ValueAsMetadata>(metadata)) {
        return KeepOwnerAlive(object, valueAsMetadata->getValue());
    }
    return object;
}

size_t LiveContextCount() {
    std::lock_guard<std::mutex> lock(registryMutex());
    return contextRegistry().size();
}

size_t LiveModuleCount() {
    std::lock_guard<std::mutex> lock(registryMutex());
    return moduleRegistry().size();
}

void DefineSymbolDispose(Napi::Env env, Napi::Function constructor) {
    Napi::Value symbolDispose = env.Global().Get("Symbol").As<Napi::Object>().Get("dispose");
    Napi::Object prototype = constructor.Get("prototype").As<Napi::Object>();
    prototype.Set(symbolDispose, prototype.Get("dispose"));
}
