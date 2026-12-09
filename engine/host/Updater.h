// Explicit native Library update actions. Background work exists only while requested.
#pragma once
#include <bcrypt.h>
#include <shellapi.h>
namespace XmpUpdates {
inline HANDLE process=nullptr;inline std::wstring output,cancel,downloadRoot;
inline std::wstring Field(const wchar_t* name){wchar_t value[32768]{};GetPrivateProfileStringW(L"update",name,L"",value,32768,output.c_str());return value;}
inline bool Busy(){return process&&WaitForSingleObject(process,0)==WAIT_TIMEOUT;}
inline bool Start(HWND window,const std::wstring& runtime,bool download){
 if(Busy())return false;if(process){CloseHandle(process);process=nullptr;}
 wchar_t local[32768]{},windows[MAX_PATH]{};GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);GetWindowsDirectoryW(windows,MAX_PATH);
 auto folder=std::wstring(local)+L"\\XMP";CreateDirectoryW(folder.c_str(),nullptr);folder+=L"\\Downloads";CreateDirectoryW(folder.c_str(),nullptr);downloadRoot=folder;
 unsigned char random[16]{};if(BCryptGenRandom(nullptr,random,sizeof(random),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return false;std::wstring name=L"request-";const wchar_t* hex=L"0123456789abcdef";for(auto b:random){name+=hex[b>>4];name+=hex[b&15];}
 output=folder+L"\\"+name+L".ini";cancel=output+L".cancel";
 auto exe=std::wstring(windows)+L"\\Sysnative\\WindowsPowerShell\\v1.0\\powershell.exe";auto cmd=L"\""+exe+L"\" -NoProfile -ExecutionPolicy Bypass -File \""+runtime+L"\\Update-XmpClient.ps1\" -Output \""+output+L"\" -CancelFile \""+cancel+L"\" -Action "+(download?L"Download":L"Check");STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION info{};
 if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,runtime.c_str(),&si,&info))return false;
 CloseHandle(info.hThread);process=info.hProcess;SetTimer(window,42,500,nullptr);return true;
}
inline void Cancel(){if(!Busy())return;HANDLE h=CreateFileW(cancel.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
inline bool HashMatches(const std::wstring& path,const std::wstring& expected){
 if(expected.size()!=64)return false;HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);if(file==INVALID_HANDLE_VALUE)return false;BY_HANDLE_FILE_INFORMATION info{};if(!GetFileInformationByHandle(file,&info)||(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){CloseHandle(file);return false;}
 BCRYPT_ALG_HANDLE algorithm=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;bool ok=BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0&&BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0)==0;
 unsigned char buffer[65536],digest[32]{};DWORD bytes=0;while(ok){if(!ReadFile(file,buffer,sizeof(buffer),&bytes,nullptr)){ok=false;break;}if(!bytes)break;ok=BCryptHashData(hash,buffer,bytes,0)==0;}if(ok)ok=BCryptFinishHash(hash,digest,sizeof(digest),0)==0;
 if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);CloseHandle(file);const wchar_t* hex=L"0123456789abcdef";std::wstring actual;for(auto b:digest){actual+=hex[b>>4];actual+=hex[b&15];}return ok&&actual==expected;
}
inline bool Install(HWND window){
 if(Busy()||Field(L"state")!=L"Ready")return false;auto file=Field(L"file");if(file.compare(0,downloadRoot.size()+1,downloadRoot+L"\\")!=0||file.find(L"..")!=std::wstring::npos||!HashMatches(file,Field(L"sha256")))return false;
 return reinterpret_cast<INT_PTR>(ShellExecuteW(window,L"open",file.c_str(),nullptr,downloadRoot.c_str(),SW_SHOWNORMAL))>32;
}
inline void Stop(){Cancel();if(process){if(WaitForSingleObject(process,2500)==WAIT_TIMEOUT)TerminateProcess(process,1);CloseHandle(process);process=nullptr;}}
}
