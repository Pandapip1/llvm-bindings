#pragma once

#include <napi.h>
#include "ExecutionEngine/LLJIT.h"

void InitExecutionEngine(Napi::Env env, Napi::Object &exports);
