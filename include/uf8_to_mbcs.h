#pragma once
#include <windows.h>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

// Converts UTF-8 to UTF-16; the result is not an Excel length-prefixed string.
inline std::wstring utf8_to_wchar(std::string_view input)
{
    if (input.empty())
        return {};

    if (input.size() > static_cast<size_t>((std::numeric_limits<int>::max)()))
        throw std::length_error("Input is too large");

    const int size = static_cast<int>(input.size());

    int wideSize = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, input.data(), size, nullptr, 0);
    if (!wideSize)
        throw std::system_error(GetLastError(), std::system_category());

    std::wstring wide(wideSize, L'\0');
    if (!MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, input.data(), size,
        wide.data(), wideSize))
        throw std::system_error(GetLastError(), std::system_category());

    return wide;
}