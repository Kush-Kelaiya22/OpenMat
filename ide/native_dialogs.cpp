#include "native_dialogs.hpp"
#include <filesystem>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shobjidl.h>
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

namespace {

std::wstring toWString(const std::string& str) {
  if (str.empty()) return L"";
  int numChars = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
  if (numChars <= 0) return L"";
  std::wstring result(numChars - 1, 0);
  MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], numChars);
  return result;
}

std::string fromWString(const wchar_t* wstr) {
  if (!wstr || !*wstr) return "";
  int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, nullptr, 0, nullptr, nullptr);
  if (sizeNeeded <= 0) return "";
  std::string result(sizeNeeded - 1, 0);
  WideCharToMultiByte(CP_UTF8, 0, wstr, -1, &result[0], sizeNeeded, nullptr, nullptr);
  return result;
}

} // namespace

namespace openmat::ide {

std::string openNativeFileDialog(const std::string& title,
                                const std::string& defaultPath,
                                const std::vector<std::pair<std::string, std::string>>& filters) {
  CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

  IFileOpenDialog* pFileOpen = nullptr;
  HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
  std::string resultPath;

  if (SUCCEEDED(hr) && pFileOpen) {
    if (!title.empty()) {
      std::wstring wtitle = toWString(title);
      pFileOpen->SetTitle(wtitle.c_str());
    }

    std::vector<COMDLG_FILTERSPEC> fileTypes;
    std::vector<std::wstring> wNames;
    std::vector<std::wstring> wSpecs;
    for (const auto& [name, spec] : filters) {
      wNames.push_back(toWString(name));
      wSpecs.push_back(toWString(spec));
      fileTypes.push_back({wNames.back().c_str(), wSpecs.back().c_str()});
    }
    if (!fileTypes.empty()) {
      pFileOpen->SetFileTypes(static_cast<UINT>(fileTypes.size()), fileTypes.data());
      pFileOpen->SetFileTypeIndex(1);
    }

    if (!defaultPath.empty()) {
      std::filesystem::path p(defaultPath);
      std::wstring wdef = p.make_preferred().wstring();
      IShellItem* pFolder = nullptr;
      if (SUCCEEDED(SHCreateItemFromParsingName(wdef.c_str(), NULL, IID_PPV_ARGS(&pFolder)))) {
        pFileOpen->SetFolder(pFolder);
        pFolder->Release();
      }
    }

    hr = pFileOpen->Show(NULL);
    if (SUCCEEDED(hr)) {
      IShellItem* pItem = nullptr;
      if (SUCCEEDED(pFileOpen->GetResult(&pItem)) && pItem) {
        PWSTR pszFilePath = nullptr;
        if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath)) && pszFilePath) {
          resultPath = fromWString(pszFilePath);
          CoTaskMemFree(pszFilePath);
        }
        pItem->Release();
      }
    }
    pFileOpen->Release();
  }

  return resultPath;
}

std::string saveNativeFileDialog(const std::string& title,
                                const std::string& defaultPath,
                                const std::string& defaultFileName,
                                const std::vector<std::pair<std::string, std::string>>& filters) {
  CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

  IFileSaveDialog* pFileSave = nullptr;
  HRESULT hr = CoCreateInstance(CLSID_FileSaveDialog, NULL, CLSCTX_ALL, IID_IFileSaveDialog, reinterpret_cast<void**>(&pFileSave));
  std::string resultPath;

  if (SUCCEEDED(hr) && pFileSave) {
    if (!title.empty()) {
      std::wstring wtitle = toWString(title);
      pFileSave->SetTitle(wtitle.c_str());
    }

    pFileSave->SetDefaultExtension(L"m");

    if (!defaultFileName.empty()) {
      std::wstring wname = toWString(defaultFileName);
      pFileSave->SetFileName(wname.c_str());
    }

    std::vector<COMDLG_FILTERSPEC> fileTypes;
    std::vector<std::wstring> wNames;
    std::vector<std::wstring> wSpecs;
    for (const auto& [name, spec] : filters) {
      wNames.push_back(toWString(name));
      wSpecs.push_back(toWString(spec));
      fileTypes.push_back({wNames.back().c_str(), wSpecs.back().c_str()});
    }
    if (!fileTypes.empty()) {
      pFileSave->SetFileTypes(static_cast<UINT>(fileTypes.size()), fileTypes.data());
      pFileSave->SetFileTypeIndex(1);
    }

    if (!defaultPath.empty()) {
      std::filesystem::path p(defaultPath);
      std::wstring wdef = p.make_preferred().wstring();
      IShellItem* pFolder = nullptr;
      if (SUCCEEDED(SHCreateItemFromParsingName(wdef.c_str(), NULL, IID_PPV_ARGS(&pFolder)))) {
        pFileSave->SetFolder(pFolder);
        pFolder->Release();
      }
    }

    hr = pFileSave->Show(NULL);
    if (SUCCEEDED(hr)) {
      IShellItem* pItem = nullptr;
      if (SUCCEEDED(pFileSave->GetResult(&pItem)) && pItem) {
        PWSTR pszFilePath = nullptr;
        if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath)) && pszFilePath) {
          resultPath = fromWString(pszFilePath);
          CoTaskMemFree(pszFilePath);
        }
        pItem->Release();
      }
    }
    pFileSave->Release();
  }

  return resultPath;
}

std::string openNativeFolderDialog(const std::string& title, const std::string& defaultPath) {
  CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

  IFileOpenDialog* pFileOpen = nullptr;
  HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
  std::string resultPath;

  if (SUCCEEDED(hr) && pFileOpen) {
    DWORD dwOptions = 0;
    if (SUCCEEDED(pFileOpen->GetOptions(&dwOptions))) {
      pFileOpen->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    }

    if (!title.empty()) {
      std::wstring wtitle = toWString(title);
      pFileOpen->SetTitle(wtitle.c_str());
    }

    if (!defaultPath.empty()) {
      std::filesystem::path p(defaultPath);
      std::wstring wdef = p.make_preferred().wstring();
      IShellItem* pFolder = nullptr;
      if (SUCCEEDED(SHCreateItemFromParsingName(wdef.c_str(), NULL, IID_PPV_ARGS(&pFolder)))) {
        pFileOpen->SetFolder(pFolder);
        pFolder->Release();
      }
    }

    hr = pFileOpen->Show(NULL);
    if (SUCCEEDED(hr)) {
      IShellItem* pItem = nullptr;
      if (SUCCEEDED(pFileOpen->GetResult(&pItem)) && pItem) {
        PWSTR pszFilePath = nullptr;
        if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath)) && pszFilePath) {
          resultPath = fromWString(pszFilePath);
          CoTaskMemFree(pszFilePath);
        }
        pItem->Release();
      }
    }
    pFileOpen->Release();
  }

  return resultPath;
}

} // namespace openmat::ide

#else
// Non-Windows stub fallback
namespace openmat::ide {
std::string openNativeFileDialog(const std::string&, const std::string&, const std::vector<std::pair<std::string, std::string>>&) { return ""; }
std::string saveNativeFileDialog(const std::string&, const std::string&, const std::string&, const std::vector<std::pair<std::string, std::string>>&) { return ""; }
std::string openNativeFolderDialog(const std::string&, const std::string&) { return ""; }
}
#endif
