#include "pation/file_utils.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static bool utf8_to_wide(const char *text, std::vector<wchar_t> &wide) {
    if (!text) return false;
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, nullptr, 0);
    if (length <= 0) return false;
    wide.resize((size_t)length);
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide.data(), length) > 0;
}

static FILE *open_utf8(const char *path, const wchar_t *mode) {
    std::vector<wchar_t> wide_path;
    if (!utf8_to_wide(path, wide_path)) return nullptr;
    return _wfopen(wide_path.data(), mode);
}

static bool replace_utf8(const char *source, const char *destination) {
    std::vector<wchar_t> wide_source, wide_destination;
    if (!utf8_to_wide(source, wide_source) || !utf8_to_wide(destination, wide_destination)) return false;
    return MoveFileExW(wide_source.data(), wide_destination.data(),
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

static void remove_utf8(const char *path) {
    std::vector<wchar_t> wide_path;
    if (utf8_to_wide(path, wide_path)) DeleteFileW(wide_path.data());
}
#else
static FILE *open_utf8(const char *path, const char *mode) {
    return path ? fopen(path, mode) : nullptr;
}

static bool replace_utf8(const char *source, const char *destination) {
    return rename(source, destination) == 0;
}

static void remove_utf8(const char *path) {
    remove(path);
}
#endif

extern "C" bool pt_copy_file_utf8(const char *source_path, const char *destination_path) {
    try {
    if (!source_path || !*source_path || !destination_path || !*destination_path) return false;

    std::string temporary_path = std::string(destination_path) + ".pation-original-" +
        std::to_string((unsigned long long)std::chrono::steady_clock::now().time_since_epoch().count());

#ifdef _WIN32
    FILE *source = open_utf8(source_path, L"rb");
    FILE *destination = open_utf8(temporary_path.c_str(), L"wb");
#else
    FILE *source = open_utf8(source_path, "rb");
    FILE *destination = open_utf8(temporary_path.c_str(), "wb");
#endif
    if (!source || !destination) {
        if (source) fclose(source);
        if (destination) fclose(destination);
        remove_utf8(temporary_path.c_str());
        return false;
    }

    bool ok = true;
    unsigned char buffer[64 * 1024];
    while (ok) {
        size_t bytes_read = fread(buffer, 1, sizeof(buffer), source);
        if (bytes_read > 0 && fwrite(buffer, 1, bytes_read, destination) != bytes_read) ok = false;
        if (bytes_read < sizeof(buffer)) {
            if (ferror(source)) ok = false;
            break;
        }
    }

    if (fflush(destination) != 0 || ferror(destination)) ok = false;
    if (fclose(source) != 0) ok = false;
    if (fclose(destination) != 0) ok = false;

    if (!ok || !replace_utf8(temporary_path.c_str(), destination_path)) {
        remove_utf8(temporary_path.c_str());
        return false;
    }
    return true;
    } catch (...) {
        return false;
    }
}
