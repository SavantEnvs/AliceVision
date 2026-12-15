// Shared helpers for the AliceVision fuzz harnesses: every AliceVision loader takes a file path
// (and some dispatch on the extension), so each input is written to a per-process scratch file
// under $TMPDIR with the suffix the loader expects.
#pragma once
#include <aliceVision/system/Logger.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

namespace avfuzz {

inline std::string scratchPath(const char* suffix)
{
    const char* tmp = std::getenv("TMPDIR");
    if (!tmp || !*tmp)
        tmp = "/tmp";
    return std::string(tmp) + "/avfuzz-" + std::to_string(getpid()) + suffix;
}

inline bool writeFile(const std::string& path, const uint8_t* data, size_t size)
{
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = size == 0 || std::fwrite(data, 1, size, f) == size;
    std::fclose(f);
    return ok;
}

// Fixed for the whole process (never changed by an input): keep Boost.Log quiet.
inline void quietLogs() { aliceVision::system::Logger::get()->setLogLevel(aliceVision::system::EVerboseLevel::Fatal); }

}  // namespace avfuzz
