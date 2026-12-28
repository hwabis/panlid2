#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <system_error>
#include <vector>

namespace panlid2::test {

class TempSilentWav {
  public:
    static constexpr uint32_t kOneSecondFrames = 8000;

    explicit TempSilentWav(const std::string& filename, uint32_t frames = 800,
                           uint32_t sampleRate = kOneSecondFrames)
        : path_(std::filesystem::temp_directory_path() / filename) {
        const uint32_t bytes = frames * 2;
        std::ofstream out(path_, std::ios::binary);

        auto put16 = [&out](uint16_t v) {
            out.put(static_cast<char>(v & 0xFF));
            out.put(static_cast<char>(v >> 8));
        };
        auto put32 = [&put16](uint32_t v) {
            put16(static_cast<uint16_t>(v & 0xFFFF));
            put16(static_cast<uint16_t>(v >> 16));
        };

        out.write("RIFF", 4);
        put32(36 + bytes);
        out.write("WAVEfmt ", 8);
        put32(16);
        put16(1); // PCM
        put16(1); // mono
        put32(sampleRate);
        put32(sampleRate * 2);
        put16(2);
        put16(16);
        out.write("data", 4);
        put32(bytes);

        const std::vector<char> silence(bytes, 0);
        out.write(silence.data(), static_cast<std::streamsize>(silence.size()));
    }

    ~TempSilentWav() {
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }

    TempSilentWav(const TempSilentWav&) = delete;
    TempSilentWav& operator=(const TempSilentWav&) = delete;

    [[nodiscard]] std::string GetPath() const { return path_.string(); }

  private:
    std::filesystem::path path_;
};

} // namespace panlid2::test
