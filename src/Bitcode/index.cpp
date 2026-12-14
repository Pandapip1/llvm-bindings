#include "Bitcode/index.h"

void InitBitCode(Napi::Env env, Napi::Object &exports) {
    InitBitcodeReader(env, exports);
    InitBitcodeWriter(env, exports);
}
