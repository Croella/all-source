#include "pch.h"
#include "assets.h"
#include "resource.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace assets
{
    constexpr const char* mod_dir = "redux/";
    constexpr char archive_magic[4] = { 'P', 'H', 'A', 'S' };
    constexpr std::uint32_t archive_version = 1;

    class archive_reader
    {
    public:
        archive_reader(const std::uint8_t* data, std::size_t size)
            : data_(data), size_(size)
        {
        }

        bool read_u32(std::uint32_t& value)
        {
            return read_raw(&value, sizeof(value));
        }

        bool read_u64(std::uint64_t& value)
        {
            return read_raw(&value, sizeof(value));
        }

        bool read_bytes(std::size_t count, const std::uint8_t*& bytes)
        {
            if (count > size_ - offset_)
                return false;
            bytes = data_ + offset_;
            offset_ += count;
            return true;
        }

    private:
        bool read_raw(void* target, std::size_t count)
        {
            const std::uint8_t* bytes = nullptr;
            if (!read_bytes(count, bytes))
                return false;
            std::memcpy(target, bytes, count);
            return true;
        }

        const std::uint8_t* data_;
        std::size_t size_;
        std::size_t offset_ = 0;
    };

    static bool is_safe_relative_path(const std::string& path)
    {
        if (path.empty() || path.front() == '/' || path.front() == '\\')
            return false;
        if (path.find(':') != std::string::npos || path.find('\\') != std::string::npos)
            return false;

        std::size_t start = 0;
        while (start <= path.size())
        {
            const std::size_t end = path.find('/', start);
            const std::string segment = path.substr(start, end == std::string::npos ? std::string::npos : end - start);
            if (segment.empty() || segment == "." || segment == "..")
                return false;
            if (end == std::string::npos)
                break;
            start = end + 1;
        }
        return true;
    }

    static bool disk_file_is_current(const std::string& path, std::uint64_t embeddedTime)
    {
        WIN32_FILE_ATTRIBUTE_DATA attributes{};
        if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &attributes))
            return false;

        ULARGE_INTEGER diskTime{};
        diskTime.LowPart = attributes.ftLastWriteTime.dwLowDateTime;
        diskTime.HighPart = attributes.ftLastWriteTime.dwHighDateTime;
        return diskTime.QuadPart >= embeddedTime;
    }

    static bool write_asset(const std::string& path, const std::uint8_t* data, std::uint32_t size, std::uint64_t embeddedTime)
    {
        if (!filesystem::write_file(path, std::string(reinterpret_cast<const char*>(data), size), false))
            return false;

        const HANDLE file = CreateFileA(path.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return true;

        FILETIME writeTime{};
        writeTime.dwLowDateTime = static_cast<DWORD>(embeddedTime & 0xFFFFFFFFull);
        writeTime.dwHighDateTime = static_cast<DWORD>(embeddedTime >> 32);
        SetFileTime(file, nullptr, nullptr, &writeTime);
        CloseHandle(file);
        return true;
    }

    void install()
    {
        HMODULE self = nullptr;
        if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&install), &self))
        {
            diag_log(__FUNCTION__ " GetModuleHandleExA failed (%lu)\n", GetLastError());
            return;
        }

        const HRSRC resource = FindResourceA(self, MAKEINTRESOURCEA(REDUX_ASSETS), MAKEINTRESOURCEA(10));
        const HGLOBAL loaded = resource ? LoadResource(self, resource) : nullptr;
        const void* data = loaded ? LockResource(loaded) : nullptr;
        const DWORD size = resource ? SizeofResource(self, resource) : 0;
        if (!data || !size)
        {
            diag_log(__FUNCTION__ " no embedded redux assets (%lu)\n", GetLastError());
            return;
        }

        archive_reader reader(static_cast<const std::uint8_t*>(data), size);
        const std::uint8_t* magic = nullptr;
        std::uint32_t version = 0;
        std::uint32_t count = 0;
        if (!reader.read_bytes(sizeof(archive_magic), magic) || std::memcmp(magic, archive_magic, sizeof(archive_magic)) != 0
            || !reader.read_u32(version) || version != archive_version || !reader.read_u32(count))
        {
            diag_log(__FUNCTION__ " embedded redux assets have an invalid header\n");
            return;
        }

        int written = 0;
        int current = 0;
        int failed = 0;
        for (std::uint32_t i = 0; i < count; ++i)
        {
            std::uint32_t pathLength = 0;
            const std::uint8_t* pathBytes = nullptr;
            std::uint64_t embeddedTime = 0;
            std::uint32_t fileSize = 0;
            const std::uint8_t* fileData = nullptr;
            if (!reader.read_u32(pathLength) || !reader.read_bytes(pathLength, pathBytes)
                || !reader.read_u64(embeddedTime) || !reader.read_u32(fileSize) || !reader.read_bytes(fileSize, fileData))
            {
                diag_log(__FUNCTION__ " embedded redux assets are truncated at entry %u\n", i);
                break;
            }

            const std::string relative(reinterpret_cast<const char*>(pathBytes), pathLength);
            if (!is_safe_relative_path(relative))
            {
                diag_log(__FUNCTION__ " skipped unsafe asset path '%s'\n", relative.c_str());
                ++failed;
                continue;
            }

            const std::string target = std::string(mod_dir) + relative;
            if (disk_file_is_current(target, embeddedTime))
            {
                ++current;
                continue;
            }

            if (write_asset(target, fileData, fileSize, embeddedTime))
            {
                diag_log(__FUNCTION__ " installed '%s' (%u bytes)\n", target.c_str(), fileSize);
                ++written;
            }
            else
            {
                diag_log(__FUNCTION__ " failed to write '%s'\n", target.c_str());
                ++failed;
            }
        }

        diag_log(__FUNCTION__ " redux assets: %d installed, %d up to date, %d failed\n", written, current, failed);
    }
}
