#include <stdafx.h>

namespace
{
template <size_t N> bool PatchFunction(uint32_t aHash, const std::array<uint8_t, N>& acBytes)
{
    const RED4ext::UniversalRelocPtr<uint8_t> func(aHash);
    const auto pLocation = func.GetAddr();

    if (pLocation == nullptr)
        return false;

    DWORD oldProtect = 0;
    VirtualProtect(pLocation, N, PAGE_EXECUTE_WRITECOPY, &oldProtect);
    std::memcpy(pLocation, acBytes.data(), N);
    VirtualProtect(pLocation, N, oldProtect, &oldProtect);

    return true;
}
} // namespace

void DisableVignettePatch()
{
    // effect::TrackItemVignette::IsValid is inlined since 2.51, make the vignette track item invalid where it was checked:
    // OnInitialize returns false (xor al, al; ret) and OnTick does nothing (ret).
    if (!PatchFunction(CyberEngineTweaks::AddressHashes::CPatches_Vignette, std::array<uint8_t, 3>{0x32, 0xC0, 0xC3}) ||
        !PatchFunction(CyberEngineTweaks::AddressHashes::CPatches_VignetteTick, std::array<uint8_t, 1>{0xC3}))
    {
        Log::Warn("Disable vignette patch: failed, could not be found");
        return;
    }

    Log::Info("Disable vignette patch: success");
}
