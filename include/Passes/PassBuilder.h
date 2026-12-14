#pragma once

#include <napi.h>
#include <llvm/Passes/PassBuilder.h>

void InitPassBuilder(Napi::Env env, Napi::Object &exports);
