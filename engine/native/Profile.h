// Shared per-user XMP preferences. No engine settings duplicated or server GUI rebuilt.
#pragma once
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
namespace XmpProfile {
inline std::wstring Path(){
#ifdef _WIN32
 wchar_t value[32768]{};auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",value,32768);if(!n||n>=32768)return {};return std::wstring(value)+L"\\XMP\\NativeProfile\\desktop.ini";
#else
 return {};
#endif
}
inline int Language(){
#ifdef _WIN32
 auto path=Path();if(path.empty())return -1;wchar_t value[16]{};GetPrivateProfileStringW(L"profile",L"language",L"",value,16,path.c_str());if(wcscmp(value,L"fa")==0)return 1;if(wcscmp(value,L"en")==0)return 0;
#endif
 return -1;
}
inline void Nickname(const char* nickname){
#ifdef _WIN32
 if(!nickname)return;std::wstring value;for(unsigned i=0;nickname[i]&&i<22;++i){auto c=static_cast<unsigned char>(nickname[i]);if(c<33||c>126)return;value+=wchar_t(c);}auto path=Path();if(!path.empty()&&!value.empty())WritePrivateProfileStringW(L"profile",L"nickname",value.c_str(),path.c_str());
#else
 (void)nickname;
#endif
}

inline void Language(bool fa){
#ifdef _WIN32
 auto path=Path();if(!path.empty())WritePrivateProfileStringW(L"profile",L"language",fa?L"fa":L"en",path.c_str());
#else
 (void)fa;
#endif
}
}
