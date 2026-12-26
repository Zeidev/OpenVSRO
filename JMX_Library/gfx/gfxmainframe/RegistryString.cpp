#include "RegistryString.h"
#include <string.h>   // strlen

// 0xBB78C0
int WriteRegistryDword(HKEY hRoot, const char* pszKey, const char* pszValue, DWORD dwValue)
{
    HKEY hKey;
    DWORD dwDisposition;
    if ( RegCreateKeyExA(hRoot, pszKey, 0, const_cast<char*>(""), 0, KEY_ALL_ACCESS, NULL, &hKey, &dwDisposition) != ERROR_SUCCESS )
        return 0;
    RegSetValueExA(hKey, pszValue, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&dwValue), sizeof(dwValue));
    RegCloseKey(hKey);
    return 1;
}

// 0xBB7930
int ReadRegistryString(HKEY hRoot, const char* pszKey, const char* pszValue, BYTE* pData, DWORD* pcbData)
{
    HKEY hKey;
    if ( RegOpenKeyExA(hRoot, pszKey, 0, KEY_ALL_ACCESS, &hKey) != ERROR_SUCCESS )
        return 0;
    DWORD dwType;
    DWORD cbData;
    RegQueryValueExA(hKey, pszValue, NULL, &dwType, NULL, &cbData);
    const bool bFits = cbData <= *pcbData;
    *pcbData = cbData;
    if ( bFits && dwType == REG_SZ )
    {
        RegQueryValueExA(hKey, pszValue, NULL, &dwType, pData, &cbData);
        RegCloseKey(hKey);
        return 1;
    }
    RegCloseKey(hKey);
    return 0;
}

// 0xBB79D0
int WriteRegistryString(HKEY hRoot, const char* pszKey, const char* pszValue, const BYTE* pData)
{
    HKEY hKey;
    DWORD dwDisposition;
    if ( RegCreateKeyExA(hRoot, pszKey, 0, const_cast<char*>(""), 0, KEY_ALL_ACCESS, NULL, &hKey, &dwDisposition) != ERROR_SUCCESS )
        return 0;
    // The size excludes the terminator, as in the original.
    RegSetValueExA(hKey, pszValue, 0, REG_SZ, pData, (DWORD)strlen(reinterpret_cast<const char*>(pData)));
    RegCloseKey(hKey);
    return 1;
}
