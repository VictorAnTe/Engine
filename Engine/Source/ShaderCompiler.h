#pragma once

#include <dxcapi.h>

// Compiles an HLSL file at runtime with DXC
bool compileShader(LPCWSTR filePath, LPCWSTR entryPoint, LPCWSTR profile, ComPtr<IDxcBlob>& code);