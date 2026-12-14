#pragma once
#include <climits>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(__EMSCRIPTEN__)
#include <unistd.h>
#elif defined(_WIN32)
// Keep Windows macros out of the renderer and GLM.
std::shared_ptr<const char> mapHarbourPack(const std::string&,size_t&);
#else
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

// Read-only backing for the tile directory and its independent zlib
// streams. A browser already has a copy in its Emscripten filesystem.
// Native builds let the OS page in the parts of the survey we actually
// visit. A read span is valid until the next read on the same thread.
class PackFile {
 size_t length=0;
 std::shared_ptr<const char> mapped;
#ifdef __EMSCRIPTEN__
 std::shared_ptr<FILE> archive;
#endif
public:
 size_t size()const{return length;}
 bool empty()const{return !length;}
 // The grade fitter also evaluates a packed survey before writing it.
 void assign(const std::string&data){
  auto owner=std::make_shared<std::string>(data);
  mapped=std::shared_ptr<const char>(owner,owner->data());
  length=owner->size();
#ifdef __EMSCRIPTEN__
  archive.reset();
#endif
 }
 void open(const std::string&name){
#ifdef _WIN32
  mapped=mapHarbourPack(name,length);
#else
  auto closeFile=[](FILE*f)noexcept{std::fclose(f);};
  std::unique_ptr<FILE,decltype(closeFile)> f(std::fopen(name.c_str(),"rb"),closeFile);
  if(!f)throw std::runtime_error("Missing "+name);
#ifdef __EMSCRIPTEN__
  if(std::fseek(f.get(),0,SEEK_END))throw std::runtime_error("Cannot seek "+name);
  auto bytes=std::ftell(f.get());
  if(bytes<=0||bytes>INT_MAX)throw std::runtime_error("Invalid size for "+name);
  length=size_t(bytes);
  mapped.reset();
  archive=std::move(f);
#else
  struct stat st{};
  if(fstat(fileno(f.get()),&st)||st.st_size<=0||st.st_size>INT_MAX)
   throw std::runtime_error("Invalid size for "+name);
  size_t bytes=size_t(st.st_size);
  void*ptr=mmap(nullptr,bytes,PROT_READ,MAP_PRIVATE,fileno(f.get()),0);
  if(ptr==MAP_FAILED)throw std::runtime_error("Cannot map "+name);
  mapped=std::shared_ptr<const char>(static_cast<const char*>(ptr),
   [bytes](const char*p){munmap(const_cast<char*>(p),bytes);});
  length=bytes;
#endif
#endif
 }
 const char* read(size_t offset,size_t count)const{
  if(offset>length||count>length-offset||!count)throw std::runtime_error("Truncated world pack");
  if(mapped)return mapped.get()+offset;
#ifdef __EMSCRIPTEN__
  // An offset read is a single MEMFS transfer. Keep the staging area at
  // the largest directory or page, not the size of the whole country.
  static thread_local std::vector<char> scratch;
  if(scratch.size()<count)scratch.resize(count);
  if(!archive||pread(fileno(archive.get()),scratch.data(),count,off_t(offset))!=ssize_t(count))
   throw std::runtime_error("Failed to read map page");
  return scratch.data();
#else
  throw std::runtime_error("Map is not open");
#endif
 }
};
