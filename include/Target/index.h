#pragma once

#include <napi.h>
#include "Target/TargetMachine.h"
#include "Target/Triple.h"

void InitTarget(Napi::Env env, Napi::Object &exports);
