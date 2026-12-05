#include <stdafx.h>

#include <string>
#include <stdarg.h>
#include <stdio.h>

std::string common::utils::to_upper(const std::string& str)
{
    std::string result = str;
    
    for (size_t i = 0; i < result.length(); i++)
    {
        result[i] = toupper(static_cast<unsigned char>(result[i]));
    }
    
    return result;
}

std::string common::utils::to_lower(const std::string& str)
{
    std::string result = str;
    
    for (size_t i = 0; i < result.length(); i++)
    {
        result[i] = tolower(static_cast<unsigned char>(result[i]));
    }
    
    return result;
}

std::string common::utils::get_gamertag()
{
    XUSER_SIGNIN_STATE signInState;
    DWORD userIndex = 0;
    
    for (DWORD i = 0; i < 4; i++)
    {
        signInState = XUserGetSigninState(i);
        if (signInState != eXUserSigninState_NotSignedIn)
        {
            userIndex = i;
            break;
        }
    }
    
    char gamertag[16];
    HRESULT hr = XUserGetName(userIndex, gamertag, sizeof(gamertag));
    
    if (SUCCEEDED(hr))
    {
        return std::string(gamertag);
    }
    
    return XORSTR("Unknown");
}

std::string common::utils::format_string(const char* format, ...)
{
    char buffer[1024];
    va_list args;
    
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    return std::string(buffer);
}