#if defined(PLATFORM_WINDOWS)
#include "core/container/String.hpp"
#include "core/debug/Assert.hpp"
#include <Windows.h>

namespace slug::core::StringUtility
{

WString GetWstring(StringView str)
{
    if (str.empty())
    {
        return {};
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);
    SLUG_ASSERT(len > 0);
    if (len <= 0)
    {
        return {};
    }
    WString result(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), result.data(), len);
    return result;
}

String GetString(WStringView wstr)
{
    if (wstr.empty())
    {
        return {};
    }
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()), nullptr, 0, nullptr, nullptr);
    SLUG_ASSERT(len > 0);
    if (len <= 0)
    {
        return {};
    }
    String result(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.data(), static_cast<int>(wstr.size()), result.data(), len, nullptr, nullptr);
    return result;
}

}
#endif
