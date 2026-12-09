// Shared per-user XMP preferences. No engine settings duplicated or server GUI rebuilt.
#pragma once
#include <string>
// The real engine preamble provides WinAPI. Pure facade fixtures deliberately
// do not import windows.h (which would add min/max and global CreateMenu).
#if defined(_WIN32) && defined(_WINDOWS_)
#define XMP_PROFILE_WINDOWS
#endif
namespace XmpProfile {
inline std::wstring Path(){
#ifdef XMP_PROFILE_WINDOWS
 wchar_t value[32768]{};auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",value,32768);if(!n||n>=32768)return {};return std::wstring(value)+L"\\XMP\\NativeProfile\\desktop.ini";
#else
 return {};
#endif
}
inline int Language(){
#ifdef XMP_PROFILE_WINDOWS
 auto path=Path();if(path.empty())return -1;wchar_t value[16]{};GetPrivateProfileStringW(L"profile",L"language",L"",value,16,path.c_str());if(wcscmp(value,L"fa")==0)return 1;if(wcscmp(value,L"en")==0)return 0;
#endif
 return -1;
}
inline void Nickname(const char* nickname){
#ifdef XMP_PROFILE_WINDOWS
 if(!nickname)return;std::wstring value;for(unsigned i=0;nickname[i]&&i<22;++i){auto c=static_cast<unsigned char>(nickname[i]);if(c<33||c>126)return;value+=wchar_t(c);}auto path=Path();if(!path.empty()&&!value.empty())WritePrivateProfileStringW(L"profile",L"nickname",value.c_str(),path.c_str());
#else
 (void)nickname;
#endif
}

inline void Language(bool fa){
#ifdef XMP_PROFILE_WINDOWS
 auto path=Path();if(!path.empty())WritePrivateProfileStringW(L"profile",L"language",fa?L"fa":L"en",path.c_str());
#else
 (void)fa;
#endif
}
}
