#pragma once

#include <napi.h>

// Kinds of objects that the binding allocates and frees, for getLiveObjectCounts.
enum class LiveKind {
    IRBuilder,
    MDBuilder,
    DIBuilder,
    TargetMachine,
    Linker,
    DataLayout,
    DebugLoc,
    APInt,
    APFloat,
    SMDiagnostic,
    DITypeRefArray,
    LLJIT,
    Handle,
    Count
};

void AddLive(LiveKind kind);

void RemoveLive(LiveKind kind);

// Counts one live object of a kind for as long as it exists.
template<LiveKind kind>
class LiveObject {
public:
    LiveObject() { AddLive(kind); }

    LiveObject(const LiveObject &) = delete;

    LiveObject &operator=(const LiveObject &) = delete;

    ~LiveObject() { RemoveLive(kind); }
};

void InitLiveObjects(Napi::Env env, Napi::Object &exports);
