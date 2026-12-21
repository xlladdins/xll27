#include <windows.h>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

// Converts a UTF-8 encoded string to a Windows-1252 encoded string.
std::string utf8_to_mbcs(std::string_view input)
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

    BOOL usedDefault = FALSE;
    int resultSize = WideCharToMultiByte(
        1252, WC_NO_BEST_FIT_CHARS, wide.data(), wideSize,
        nullptr, 0, nullptr, &usedDefault);
    if (!resultSize)
        throw std::system_error(GetLastError(), std::system_category());
    if (usedDefault)
        throw std::runtime_error("Character not representable in Windows-1252");

    std::string result(resultSize, '\0');
    if (!WideCharToMultiByte(
        1252, WC_NO_BEST_FIT_CHARS, wide.data(), wideSize,
        result.data(), resultSize, nullptr, &usedDefault))
        throw std::system_error(GetLastError(), std::system_category());
    if (usedDefault)
        throw std::runtime_error("Character not representable in Windows-1252");

    return result;
}