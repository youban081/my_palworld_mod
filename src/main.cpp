#include <palworld_optimizer/core.hpp>
#include <Mod/CppUserModBase.hpp>
#include <windows.h>
#include <bcrypt.h>
#include <fstream>

namespace {
constexpr std::string_view expected_ue4ss = "2d76eee05cd3de480539f1d96da7366bf8fe445ef6b85a5c9ddd38bd503e508e";
std::expected<std::string, std::string> module_hash(HMODULE module) {
    std::wstring path(32768, L'\0');
    const auto length = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length >= path.size()) return std::unexpected("UE4SS path unavailable");
    path.resize(length);
    BCRYPT_ALG_HANDLE algorithm{};
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        return std::unexpected("SHA256 provider unavailable");
    struct AlgorithmGuard { BCRYPT_ALG_HANDLE value; ~AlgorithmGuard() { BCryptCloseAlgorithmProvider(value, 0); } } guard{algorithm};
    BCRYPT_HASH_HANDLE hash{};
    if (BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) < 0)
        return std::unexpected("SHA256 context unavailable");
    struct HashGuard { BCRYPT_HASH_HANDLE value; ~HashGuard() { BCryptDestroyHash(value); } } hash_guard{hash};
    std::ifstream file(std::filesystem::path(path), std::ios::binary);
    if (!file) return std::unexpected("UE4SS file unreadable");
    std::array<unsigned char, 32768> buffer{};
    while (file) {
        file.read(reinterpret_cast<char*>(buffer.data()), buffer.size());
        if (file.gcount() && BCryptHashData(hash, buffer.data(), static_cast<ULONG>(file.gcount()), 0) < 0)
            return std::unexpected("SHA256 update failed");
    }
    if (!file.eof()) return std::unexpected("UE4SS read failed");
    std::array<unsigned char, 32> digest{};
    if (BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) < 0)
        return std::unexpected("SHA256 finish failed");
    std::string result;
    constexpr char digits[] = "0123456789abcdef";
    for (const auto byte : digest) { result += digits[byte >> 4]; result += digits[byte & 15]; }
    return result;
}
std::filesystem::path mod_directory() {
    HMODULE self{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&mod_directory), &self)) throw std::runtime_error("Module lookup failed");
    std::wstring name(32768, L'\0');
    const auto size = GetModuleFileNameW(self, name.data(), static_cast<DWORD>(name.size()));
    if (!size || size >= name.size()) throw std::runtime_error("Module path invalid");
    name.resize(size);
    return std::filesystem::path(name).parent_path().parent_path();
}
class PalworldOptimizer final : public RC::CppUserModBase {
    std::unique_ptr<po::OptimizerCore> core_;
    bool failed_{};
public:
    PalworldOptimizer() {
        ModName = STR("palworld_optimizer");
        ModVersion = STR("0.1.0");
        ModDescription = STR("Safe process profiler and optimizer infrastructure; game mutations unavailable");
        ModAuthors = STR("my_palworld_mod");
    }
    void on_update() override {
        if (failed_) return;
        try {
            if (!core_) {
                // Core is created on its owning UE4SS event-loop thread, rather
                // than in the loader callback. No UObject access on this thread.
                const auto root = mod_directory();
                auto config = po::load_configuration(root / "config" / "optimizer.toml");
                std::filesystem::create_directories(root / "logs");
                std::ofstream status(root / "logs" / "status.txt", std::ios::trunc);
                status << "palworld_optimizer 0.1.0\nUE4SS ba2efd55 adapter\n"
                    << "Chunk Loader: absent (independent operation)\n"
                    << "Engine mutations: unavailable; original behavior preserved\n"
                    << "FPS: unavailable (no verified game frame hook)\n";
                for (const auto& warning : config.warnings) status << warning << '\n';
                core_ = std::make_unique<po::OptimizerCore>(std::move(config), root / "logs");
            }
            core_->update();
        } catch (...) {
            failed_ = true;
            core_.reset(); // RAII joins I/O worker before returning.
            OutputDebugStringW(L"palworld_optimizer: module disabled after initialization/update failure\n");
        }
    }
};
}
extern "C" __declspec(dllexport) RC::CppUserModBase* start_mod() noexcept {
    try {
        const auto module = GetModuleHandleW(L"UE4SS.dll");
        if (!module) return nullptr;
        const auto hash = module_hash(module);
        if (!hash || *hash != expected_ue4ss) {
            OutputDebugStringW(L"palworld_optimizer: incompatible UE4SS; refusing to construct C++ mod\n");
            return nullptr;
        }
        return new PalworldOptimizer;
    } catch (...) { return nullptr; }
}
extern "C" __declspec(dllexport) void uninstall_mod(RC::CppUserModBase* mod) noexcept {
    try { delete mod; } catch (...) { OutputDebugStringW(L"palworld_optimizer: shutdown failure\n"); }
}
