// Turns shaders.hlsl into numbers inside the game (shaders.gen.hpp), so the game needs no extra
// files. Use: build_shaders <dxcompiler.dll> <shaders.hlsl> <shaders.gen.hpp> <hash of the source>
#include <initguid.h>
#include <windows.h>
#include <dxcapi.h>

#include <cstdio>
#include <string>

struct Program {
  const char* name;
  const wchar_t* start;
  const wchar_t* kind;
  const wchar_t* define;
};
static const Program PROGRAMS[] = {
    {"shapeVertex", L"shapeVertex", L"vs_6_0", nullptr}, {"shapePixel", L"shapePixel", L"ps_6_0", nullptr},
    {"addedPixel", L"shapePixel", L"ps_6_0", L"ADDED"},  {"fullVertex", L"fullVertex", L"vs_6_0", nullptr},
    {"skyPixel", L"skyPixel", L"ps_6_0", nullptr},       {"blurPixel", L"blurPixel", L"ps_6_0", nullptr},
    {"shrinkPixel", L"shrinkPixel", L"ps_6_0", nullptr}, {"growPixel", L"growPixel", L"ps_6_0", nullptr},
    {"finishPixel", L"finishPixel", L"ps_6_0", nullptr}, {"tracedPixel", L"shapePixel", L"ps_6_5", L"RAYS"},
    {"tracedSky", L"skyPixel", L"ps_6_5", L"RAYS"},      {"flatVertex", L"flatVertex", L"vs_6_0", nullptr},
    {"flatPixel", L"flatPixel", L"ps_6_0", nullptr},
};

int main(int count, char** words) {
  if (count < 5) return 1;
  const HMODULE library = LoadLibraryA(words[1]);
  if (!library) {
    printf("Could not open the shader compiler: %s\n", words[1]);
    return 1;
  }
  const auto create =
      reinterpret_cast<DxcCreateInstanceProc>(reinterpret_cast<void*>(GetProcAddress(library, "DxcCreateInstance")));
  IDxcCompiler3* compiler = nullptr;
  if (!create || FAILED(create(CLSID_DxcCompiler, __uuidof(IDxcCompiler3), reinterpret_cast<void**>(&compiler))))
    return 1;

  FILE* in = fopen(words[2], "rb");
  if (!in) return 1;
  std::string source;
  char part[4096];
  for (size_t got; (got = fread(part, 1, sizeof part, in)) > 0;) source.append(part, got);
  fclose(in);

  std::string out = std::string("// Source: ") + words[4] +
                    "\n// Made by build_shaders.cpp from shaders.hlsl. Do not change it by hand.\n#pragma once\n";
  bool good = true;
  for (const Program& program : PROGRAMS) {
    const DxcBuffer buffer = {source.data(), source.size(), DXC_CP_UTF8};
    const wchar_t* options[] = {L"-T",         program.kind, L"-E",
                                program.start, L"-O3",       L"-HV",
                                L"2021",       L"-D",        program.define ? program.define : L"USUAL"};
    IDxcResult* result = nullptr;
    if (FAILED(compiler->Compile(&buffer, options, std::size(options), nullptr, __uuidof(IDxcResult),
                                 reinterpret_cast<void**>(&result))))
      return 1;
    IDxcBlobUtf8* messages = nullptr;
    result->GetOutput(DXC_OUT_ERRORS, __uuidof(IDxcBlobUtf8), reinterpret_cast<void**>(&messages), nullptr);
    if (messages && messages->GetStringLength()) printf("%s:\n%s\n", program.name, messages->GetStringPointer());
    HRESULT status;
    result->GetStatus(&status);
    IDxcBlob* code = nullptr;
    if (FAILED(status) ||
        FAILED(result->GetOutput(DXC_OUT_OBJECT, __uuidof(IDxcBlob), reinterpret_cast<void**>(&code), nullptr))) {
      good = false;
      continue;
    }
    const auto* bytes = static_cast<const unsigned char*>(code->GetBufferPointer());
    out += std::string("static const unsigned char ") + program.name + "[] = {";
    char text[8];
    for (size_t i = 0; i < code->GetBufferSize(); i++) {
      snprintf(text, sizeof text, "%d,", bytes[i]);
      out += text;
      if (i % 64 == 63) out += "\n";
    }
    out += "};\n";
  }
  if (!good) return 1;
  FILE* file = fopen(words[3], "wb");
  if (!file) return 1;
  fwrite(out.data(), 1, out.size(), file);
  fclose(file);
}
