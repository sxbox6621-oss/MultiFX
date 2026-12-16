#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <filesystem>
#include <string>
#include <iterator>
#include <cwchar>
#include <system_error>
namespace fs=std::filesystem;
static constexpr wchar_t product[]=L"AjavMFX 2.0 VST2 Installer";
static fs::path executable(){wchar_t p[32768]{};DWORD n=GetModuleFileNameW(nullptr,p,DWORD(std::size(p)));return n&&n<std::size(p)?fs::path(p):fs::path{};}
static fs::path defaultPath(){PWSTR p=nullptr;fs::path result;if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&p))){result=fs::path(p)/L"VSTPlugins";CoTaskMemFree(p);}return result;}
static int CALLBACK browseCallback(HWND h,UINT msg,LPARAM,LPARAM data){if(msg==BFFM_INITIALIZED&&data)SendMessageW(h,BFFM_SETSELECTIONW,TRUE,data);return 0;}
static fs::path browse(const wchar_t*title){auto initial=defaultPath();std::error_code ec;if(!initial.empty())fs::create_directories(initial,ec);wchar_t display[MAX_PATH]{};BROWSEINFOW bi{};bi.pszDisplayName=display;bi.lpszTitle=title;bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;bi.lpfn=browseCallback;bi.lParam=reinterpret_cast<LPARAM>(initial.c_str());auto pidl=SHBrowseForFolderW(&bi);if(!pidl)return {};wchar_t selected[MAX_PATH]{};BOOL ok=SHGetPathFromIDListW(pidl,selected);CoTaskMemFree(pidl);return ok?fs::path(selected):fs::path{};}
static bool operate(const fs::path&folder,bool remove,bool silent){
 std::error_code ec;fs::path dest=folder/L"AjavMFX.dll";
 if(folder.empty())return false;
 if(remove){if(!fs::exists(dest,ec)){if(!silent)MessageBoxW(nullptr,L"No AjavMFX.dll was found in this folder.",product,MB_OK|MB_ICONINFORMATION);return true;}if(!silent&&MessageBoxW(nullptr,(L"Remove only this file?\n\n"+dest.wstring()).c_str(),product,MB_YESNO|MB_ICONQUESTION)!=IDYES)return false;bool ok=fs::remove(dest,ec);if(!ok&&!silent)MessageBoxW(nullptr,L"Unable to remove AjavMFX.dll. Close your DAW and check folder permissions.",product,MB_OK|MB_ICONERROR);return ok;}
 auto source=executable().parent_path()/L"AjavMFX.dll";if(!fs::is_regular_file(source,ec)){if(!silent)MessageBoxW(nullptr,L"AjavMFX.dll must be next to this installer. Extract all files from the ZIP first.",product,MB_OK|MB_ICONERROR);return false;}
 if(!fs::create_directories(folder,ec)&&ec){if(!silent)MessageBoxW(nullptr,L"Cannot create the target folder. Choose a folder you can write to.",product,MB_OK|MB_ICONERROR);return false;}
 if(fs::exists(dest,ec)&&fs::equivalent(source,dest,ec))return true;
 if(!silent&&fs::exists(dest,ec)&&MessageBoxW(nullptr,(L"Replace the existing AjavMFX.dll?\n\n"+dest.wstring()).c_str(),product,MB_YESNO|MB_ICONQUESTION)!=IDYES)return false;
 if(!CopyFileW(source.c_str(),dest.c_str(),FALSE)){if(!silent)MessageBoxW(nullptr,L"Copy failed. Close your DAW and choose a writable VST2 folder.",product,MB_OK|MB_ICONERROR);return false;}
 return true;
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
 int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(argc==3&&(!wcscmp(argv[1],L"--install-dir")||!wcscmp(argv[1],L"--remove-dir"))){bool remove=!wcscmp(argv[1],L"--remove-dir");fs::path p(argv[2]);LocalFree(argv);return operate(p,remove,true)?0:1;}
 if(argv)LocalFree(argv);HRESULT co=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(co))return 1;
 int choice=MessageBoxW(nullptr,L"AjavMFX 2.0 - Windows 64-bit VST2\n\nYES: Install or update AjavMFX\nNO: Remove AjavMFX\nCANCEL: Exit\n\nChoose the VST2 folder configured in your DAW. The installer does not alter registry or DAW settings.",product,MB_YESNOCANCEL|MB_ICONINFORMATION);
 if(choice==IDCANCEL){CoUninitialize();return 0;}bool remove=choice==IDNO;auto path=browse(remove?L"Select folder containing AjavMFX.dll":L"Select your DAW's 64-bit VST2 plug-in folder");
 if(path.empty()){CoUninitialize();return 0;}bool ok=operate(path,remove,false);
 if(ok)MessageBoxW(nullptr,remove?L"Removal complete. Rescan your DAW's VST2 folder.":L"Installation complete. Add the selected folder to your DAW's VST2 paths if needed, then rescan.",product,MB_OK|MB_ICONINFORMATION);CoUninitialize();return ok?0:1;
}
