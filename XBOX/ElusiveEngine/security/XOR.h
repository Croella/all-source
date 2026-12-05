#pragma once
#include <string.h>
#include <wchar.h>

#define XOR_KEY_CHAR 0x3A7F9E2D
#define XOR_KEY_WIDE 0xF4E8D2A9

template<int N>
class XorString
{
private:
	char m_encrypted[N];
    
public:
	__forceinline XorString(const char* str)
	{
        for (int i = 0; i < N; i++)
        {
            m_encrypted[i] = 0;
        }

		for (int i = 0; i < N - 1; i++)
		{
			m_encrypted[i] = str[i] ^ ((XOR_KEY_CHAR >> ((i % 4) * 8)) & 0xFF);
		}
	}
    
	__forceinline const char* decrypt() const
	{
		static char buffer[N];
		for (int i = 0; i < N - 1; i++)
		{
			buffer[i] = m_encrypted[i] ^ ((XOR_KEY_CHAR >> ((i % 4) * 8)) & 0xFF);
		}
		buffer[N - 1] = '\0';
		return buffer;
	}
};

template<int N>
class XorWideString
{
private:
	wchar_t m_encrypted[N];
    
public:
	__forceinline XorWideString(const wchar_t* str)
	{
        for (int i = 0; i < N; i++)
        {
            m_encrypted[i] = 0;
        }

		for (int i = 0; i < N - 1; i++)
		{
			m_encrypted[i] = str[i] ^ ((XOR_KEY_WIDE >> ((i % 2) * 16)) & 0xFFFF);
		}
	}
    
	__forceinline const wchar_t* decrypt() const
	{
		static wchar_t buffer[N];
		for (int i = 0; i < N - 1; i++)
		{
			buffer[i] = m_encrypted[i] ^ ((XOR_KEY_WIDE >> ((i % 2) * 16)) & 0xFFFF);
		}
		buffer[N - 1] = L'\0';
		return buffer;
	}
};

#define XORSTR(str) XorString<sizeof(str)>(str).decrypt()
#define XORWSTR(str) XorWideString<sizeof(L##str)/sizeof(wchar_t)>(L##str).decrypt()