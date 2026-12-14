#pragma once
#include "QuartzProfile.hpp"

namespace gbb::profile {
struct DynamicDeltaVariant {
    uint32_t swing, dynamic, end, callReturn, deltaReturn;
    uint64_t fingerprint;
};
inline constexpr DynamicDeltaVariant DynamicDeltaVariants[]{
    {0x280b0,0x2f360,0x3334f,0x28de5,0x2f5ae,0x8ef2b155005126e4ull},
    {0xcc8e0,0xd3450,0xd6fda,0xcd38b,0xd36aa,0x1d5343175421cd10ull}
};
inline uint64_t SwingCodeFingerprint(const unsigned char* code,size_t size) {
    uint64_t hash = 14695981039346656037ull;
    for (size_t i=0;i<size;++i) hash = (hash^code[i])*1099511628211ull;
    return hash;
}
inline const DynamicDeltaVariant* VerifyDynamicDeltas(HMODULE module,uintptr_t swing) {
    __try {
        const auto base = reinterpret_cast<uintptr_t>(module);
        const auto size = ImageSize(module);
        for (const auto& v : DynamicDeltaVariants) {
            if (swing != base+v.swing) continue;
            const auto* begin = reinterpret_cast<const unsigned char*>(base+v.dynamic);
            if (v.end>size || v.callReturn>size || !Executable(begin) ||
                !ExactFunction(base,v.dynamic,v.end) || !RelativeCall(base,v.callReturn,v.dynamic) ||
                SwingCodeFingerprint(begin,v.end-v.dynamic)!=v.fingerprint) return nullptr;
            return &v;
        }
        return nullptr;
    } __except(EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
inline uintptr_t VerifyDynamicDeltaCaller(HMODULE module, uintptr_t swing, const void* delta) {
    const auto* v = VerifyDynamicDeltas(module, swing);
    if (!v || v->deltaReturn < v->dynamic + 6 || v->deltaReturn >= v->end || !delta) return 0;
    __try {
        const auto pc = reinterpret_cast<uintptr_t>(module) + v->deltaReturn;
        const auto* call = reinterpret_cast<const unsigned char*>(pc - 6);
        if (call[0] != 0xff || call[1] != 0x15) return 0;
        int32_t relative{};
        std::memcpy(&relative, call + 2, sizeof(relative));
        const void* actual{};
        std::memcpy(&actual, reinterpret_cast<const void*>(pc + relative), sizeof(actual));
        return actual == delta ? pc : 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
} // namespace gbb::profile
