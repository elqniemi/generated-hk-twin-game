#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "pack_file.hpp"
#include <windows.h>

std::shared_ptr<const char> mapHarbourPack(const std::string&name,size_t&length){
 // Asset paths are relative ASCII, with the working directory already
 // selected in wide characters by the Windows entry point.
 HANDLE file=CreateFileA(name.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE)throw std::runtime_error("Missing "+name);
 LARGE_INTEGER size{};
 if(!GetFileSizeEx(file,&size)||size.QuadPart<=0||size.QuadPart>INT_MAX){
  CloseHandle(file);
  throw std::runtime_error("Invalid size for "+name);
 }
 HANDLE mapping=CreateFileMappingW(file,nullptr,PAGE_READONLY,0,0,nullptr);
 CloseHandle(file);
 if(!mapping)throw std::runtime_error("Cannot map "+name);
 auto*view=static_cast<const char*>(MapViewOfFile(mapping,FILE_MAP_READ,0,0,0));
 CloseHandle(mapping);
 if(!view)throw std::runtime_error("Cannot read "+name);
 length=size_t(size.QuadPart);
 return std::shared_ptr<const char>(view,[](const char*data){UnmapViewOfFile(data);});
}
#endif
