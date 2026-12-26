#include "app_icon.hpp"

#include <windows.h>
#include <shellapi.h>
#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

static AppIcon readShortcut(const std::wstring& path)
{
    ComPtr<IWICImagingFactory> factory;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))))
        return {};

    SHFILEINFOW info{};
    if (!SHGetFileInfoW(path.c_str(), 0, &info, sizeof(info), SHGFI_ICON | SHGFI_LARGEICON))
        return {};

    ComPtr<IWICBitmap> bitmap;
    const HRESULT result = factory->CreateBitmapFromHICON(info.hIcon, &bitmap);
    DestroyIcon(info.hIcon);
    if (FAILED(result))
        return {};

    // Raylib expects straight alpha and RGBA channel order.
    ComPtr<IWICBitmapSource> pixels;
    if (FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppRGBA, bitmap.Get(), &pixels)))
        return {};

    UINT width = 0, height = 0;
    if (FAILED(pixels->GetSize(&width, &height)) || !width || !height || width > 512 || height > 512)
        return {};

    AppIcon icon{static_cast<int>(width), static_cast<int>(height)};
    const UINT size = width * height * 4;
    icon.rgba.resize(size);
    if (FAILED(pixels->CopyPixels(nullptr, width * 4, size, icon.rgba.data())))
        return {};
    return icon;
}

AppIcon readAppIcon(const std::wstring& path)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return {};
    AppIcon icon = readShortcut(path);
    CoUninitialize();
    return icon;
}
