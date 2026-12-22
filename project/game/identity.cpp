#include "identity.hpp"
#include <windows.h>

#include <array>
#include <bcrypt.h>
#include <build_profile.hpp>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <platform/memory.hpp>
#include <vector>
namespace bhop {
bool verify_identity(std::uintptr_t client) {
    const auto base = reinterpret_cast<HMODULE>(client);
    wchar_t path[32768]{};
    if (!GetModuleFileNameW(base, path, 32768)) {
        return false;
    }
    const auto dos = memory::read<IMAGE_DOS_HEADER>(client);
    if (dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < 0 || dos.e_lfanew > 0x100000) {
        return false;
    }
    const auto nt = memory::read<IMAGE_NT_HEADERS64>(client + dos.e_lfanew);
    if (nt.Signature != IMAGE_NT_SIGNATURE ||
        nt.OptionalHeader.SizeOfImage != build_profile::image_size) {
        return false;
    }
    std::ifstream file(std::filesystem::path(path), std::ios::binary | std::ios::ate);
    if (!file || file.tellg() != static_cast<std::streamoff>(build_profile::file_size)) {
        return false;
    }
    std::vector<unsigned char> data(build_profile::file_size);
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(data.data()), data.size())) {
        return false;
    }
    struct Algorithm {
        BCRYPT_ALG_HANDLE h{};
        ~Algorithm() {
            if (h) {
                BCryptCloseAlgorithmProvider(h, 0);
            }
        }
    } alg;
    std::array<unsigned char, 32> hash{};
    if (BCryptOpenAlgorithmProvider(&alg.h, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0 ||
        BCryptHash(alg.h, nullptr, 0, data.data(), static_cast<ULONG>(data.size()), hash.data(),
                   32) < 0 ||
        hash != build_profile::sha256) {
        return false;
    }
    // Compare every function used against the verified file before patching code.
    const std::uintptr_t functions[]{
        build_profile::create_move,        build_profile::get_usercmd,
        build_profile::get_usercmd_base,   build_profile::serialize_move_crc,
        build_profile::trace_ray,          build_profile::trace_filter_set_collision,
        build_profile::subtick_move_alloc, build_profile::utl_vector_push};
    for (auto rva : functions) {
        bool found = false;
        for (unsigned i = 0; i < nt.FileHeader.NumberOfSections; ++i) {
            const auto s = memory::read<IMAGE_SECTION_HEADER>(
                client + dos.e_lfanew + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) +
                nt.FileHeader.SizeOfOptionalHeader + i * sizeof(IMAGE_SECTION_HEADER));
            if (rva >= s.VirtualAddress && rva + 16 <= s.VirtualAddress + s.SizeOfRawData) {
                const auto raw = s.PointerToRawData + rva - s.VirtualAddress;
                std::array<unsigned char, 16> bytes{};
                if (raw + 16 > data.size() || !memory::try_copy(client + rva, bytes.data(), 16) ||
                    std::memcmp(bytes.data(), data.data() + raw, 16)) {
                    return false;
                }
                found = true;
                break;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

} // namespace bhop
