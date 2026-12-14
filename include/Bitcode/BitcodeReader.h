#pragma once

#include <napi.h>
#include <llvm/Bitcode/BitcodeReader.h>

void InitBitcodeReader(Napi::Env env, Napi::Object &exports);
