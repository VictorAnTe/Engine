#include "Globals.h"
#include "ShaderCompiler.h"

bool compileShader(LPCWSTR filePath, LPCWSTR entryPoint, LPCWSTR profile, ComPtr<IDxcBlob>& code)
{
    ComPtr<IDxcUtils> utils;
    if (FAILED(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&utils))))
    {
        return false;
    }

    ComPtr<IDxcCompiler3> compiler;
    if (FAILED(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler))))
    {
        return false;
    }

    ComPtr<IDxcBlobEncoding> source;
    if (FAILED(utils->LoadFile(filePath, nullptr, &source)))
    {
        LOG("Error loading shader %ls", filePath);
        return false;
    }

    const DxcBuffer buffer = { source->GetBufferPointer(), source->GetBufferSize(), DXC_CP_ACP };

    LPCWSTR args[] =
    {
        filePath,
        L"-E", entryPoint,
        L"-T", profile,
#ifdef _DEBUG
        L"-Zi", L"-Od", L"-Qembed_debug"
#endif
    };

    ComPtr<IDxcResult> result;
    if (FAILED(compiler->Compile(&buffer, args, _countof(args), nullptr, IID_PPV_ARGS(&result))))
    {
        return false;
    }

    ComPtr<IDxcBlobUtf8> errors;
    result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&errors), nullptr);
    if (errors && errors->GetStringLength() > 0)
    {
        // Limit the length, because log() has a fixed size buffer
        LOG("Compilation messages:\n%.3500s", errors->GetStringPointer());
    }

    // Compile succeeds even if the shader has errors, which are reported in the status
    HRESULT status = E_FAIL;
    if (FAILED(result->GetStatus(&status)) || FAILED(status))
    {
        return false;
    }

    return SUCCEEDED(result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&code), nullptr));
}