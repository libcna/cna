// SPDX-License-Identifier: MS-PL
#include "CNA/Internal/Renderers/Common/RenderTargetSamplePolicy.hpp"
// DX9 Phase D9-3 (D9-30/D9-31): real device creation + Clear/Present/ReadBackbuffer.
// Phase D9-6 (D9-60/D9-61/D9-62) render states landed here too, forced in early: GraphicsDevice's
// own constructor unconditionally pushes BlendState/DepthStencilState/RasterizerState defaults, so
// none of those methods could stay throwing stubs once a real device exists (see ApplyBlendState's
// own comment in the header for the full explanation).
// CNA/Logger.hpp (via LogLevel.hpp/LogCategory.hpp) must be included before
// DirectX9Renderer.hpp -- the latter drags in d3d9.h -> windows.h, which #defines a plain
// macro ERROR (wingdi.h) that collides with LogLevel::ERROR/LogCategory::ERROR's own enumerator
// names if windows.h is parsed first.
#include "CNA/Logger.hpp"
#include "CNA/ShaderLanguageEXT.hpp"
#include "System/NotSupportedException.hpp"
#include "CNA/Internal/Renderers/DirectX9/DirectX9Renderer.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9ProfileCapabilities.hpp"
#include "CNA/Internal/Renderers/Common/NotYetImplemented.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9Buffers.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9ConstantUpload.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9EffectRenderer.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9FormatMapping.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9ShaderCache.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9ShaderDispatch.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9StateMapping.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9Textures.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9RenderTargets.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9OcclusionQuery.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9SpriteBatch.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9VertexDeclarations.hpp"

#include "Microsoft/Xna/Framework/Graphics/DepthFormat.hpp"
#include "Microsoft/Xna/Framework/Graphics/DeviceLostException.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsProfile.hpp"
#include "Microsoft/Xna/Framework/Graphics/NoSuitableGraphicsDeviceException.hpp"
#include "Microsoft/Xna/Framework/Graphics/SurfaceFormat.hpp"

#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <stdexcept>

namespace CNA::Internal::Renderers::DirectX9
{
    namespace
    {
        std::string FormatHr(HRESULT hr)
        {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "0x%08lX", static_cast<unsigned long>(hr));
            return buf;
        }

        /// D3DCOLOR_COLORVALUE truncates to 8 bits, so a component above 1 wraps (4.0 -> 252)
        /// instead of saturating as XNA's Clear(Vector4) does on an 8-bit target.
        D3DCOLOR SaturatedColorValue(float r, float g, float b, float a)
        {
            const auto unit = [](float v) { return std::clamp(v, 0.0f, 1.0f); };
            return D3DCOLOR_COLORVALUE(unit(r), unit(g), unit(b), unit(a));
        }

        const char* HResultName(HRESULT hr)
        {
            switch (hr)
            {
            case D3D_OK:                    return "D3D_OK";
            case D3DERR_INVALIDCALL:        return "D3DERR_INVALIDCALL";
            case D3DERR_DEVICELOST:         return "D3DERR_DEVICELOST";
            case D3DERR_DEVICENOTRESET:     return "D3DERR_DEVICENOTRESET";
            case D3DERR_OUTOFVIDEOMEMORY:   return "D3DERR_OUTOFVIDEOMEMORY";
            case D3DERR_NOTFOUND:           return "D3DERR_NOTFOUND";
            case E_OUTOFMEMORY:             return "E_OUTOFMEMORY";
            default:                        return "unknown HRESULT";
            }
        }

        std::string DescribeHr(HRESULT hr)
        {
            return std::string(HResultName(hr)) + " (" + FormatHr(hr) + ")";
        }

        constexpr unsigned int kUnsafeBlendState = 1u << 0;
        constexpr unsigned int kUnsafeDepthState = 1u << 1;
        constexpr unsigned int kUnsafeRasterizerState = 1u << 2;
        constexpr unsigned int kUnsafeViewport = 1u << 3;
        constexpr unsigned int kUnsafeScissor = 1u << 4;
        constexpr unsigned int kUnsafeTargetBinding = 1u << 5;

        constexpr std::size_t NativeOperationIndex(D3D9NativeOperationEXT operation)
        {
            return static_cast<std::size_t>(operation);
        }

        /// D9-82/GLTF-394: XNA's four topologies plus CNAEXT PointListEXT map explicitly --
        /// D3D9's DrawPrimitive/DrawIndexedPrimitive already take a PrimitiveCount directly (not a
        /// raw vertex/index count), so no vertex-count conversion helper is needed here.
        D3DPRIMITIVETYPE ToD3D9Topology(PrimitiveType pt)
        {
            switch (pt)
            {
            case PrimitiveType::TriangleList:  return D3DPT_TRIANGLELIST;
            case PrimitiveType::TriangleStrip: return D3DPT_TRIANGLESTRIP;
            case PrimitiveType::LineList:      return D3DPT_LINELIST;
            case PrimitiveType::LineStrip:     return D3DPT_LINESTRIP;
            case PrimitiveType::PointListEXT:  return D3DPT_POINTLIST;
            }
            throw std::runtime_error(
                "DirectX9 renderer does not support the requested PrimitiveType value");
        }

        using Microsoft::Xna::Framework::Graphics::DepthFormat;

        bool HasDepthBuffer(int depthStencilFormatOrdinal)
        {
            return static_cast<DepthFormat>(depthStencilFormatOrdinal) != DepthFormat::None;
        }

        bool HasStencilBuffer(int depthStencilFormatOrdinal)
        {
            return static_cast<DepthFormat>(depthStencilFormatOrdinal) == DepthFormat::Depth24Stencil8;
        }

        // D9-30 real-hardware finding, verified against real Wine+DXVK (not assumed): a D3D9
        // swap-chain back buffer is restricted to a small set of DISPLAY-compatible D3DFORMATs
        // (traditionally D3DFMT_A8R8G8B8/X8R8G8B8/A2R10G10B10/X1R5G5B5/R5G6B5) -- this is a real
        // D3D9 API restriction (DXVK correctly replicates it, confirmed by
        // D3D9DeviceEx::ResetSwapChain: "Unsupported backbuffer format: D3D9Format::A8B8G8R8"),
        // NOT a DXVK quirk. D3D9FormatMapping::SurfaceFormatToD3D9() maps SurfaceFormat::Color to
        // D3DFMT_A8B8G8R8 -- correct for a general TEXTURE (D9-50), where that restriction does
        // not apply, but genuinely invalid for the swap chain specifically. Real D3D9 hardware
        // creates the back buffer as D3DFMT_A8R8G8B8 (its display-compatible BGRA sibling, same
        // alpha, same bit depth) when SurfaceFormat::Color is requested -- ReadBackbuffer() already
        // handles both A8B8G8R8 and A8R8G8B8 byte orders, so this substitution stays fully correct
        // end to end. Every other mapped format either is already display-compatible (R5G6B5,
        // ColorBgraEXT's own A8R8G8B8) or was never a sane back-buffer choice regardless (e.g. a
        // compressed format) -- this substitution is therefore scoped to the one real, confirmed
        // case, not a blanket "just try something else" fallback.
        D3DFORMAT BackBufferDisplayFormatForD3D9(D3DFORMAT requested)
        {
            if (requested == D3DFMT_A8B8G8R8) return D3DFMT_A8R8G8B8;
            return requested;
        }
    }

    DirectX9Renderer::DirectX9Renderer(const GraphicsRendererCreateArgs& args)
        : surface_(args.surface, "DirectX9Renderer")
        , virtualWidth_(args.virtualWidth)
        , virtualHeight_(args.virtualHeight)
        , presentationMode_(static_cast<int>(args.presentationMode))
        , backBufferFormatOrdinal_(args.backBufferFormat)
        , depthStencilFormatOrdinal_(args.depthStencilFormat)
        , activeDepthStencilFormatOrdinal_(args.depthStencilFormat)
        , isFullScreen_(args.isFullScreen)
        , swapInterval_(args.swapInterval)
        , graphicsProfileOrdinal_(args.graphicsProfile)
        , deviceEventCallback_(args.deviceEventCallback)
    {
        CNA::Platform::Win32NativeWindow nativeWindow;
        if (!CNA::Platform::TryGetWin32(surface_.GetNativeHandle(), nativeWindow))
            throw std::runtime_error("DirectX9Renderer requires a Win32 native window.");
        hwnd_ = static_cast<HWND>(nativeWindow.hwnd);

        const auto drawableSize = surface_.GetDrawableSize();
        width_ = drawableSize.width;
        height_ = drawableSize.height;
        if (width_ <= 0) width_ = args.virtualWidth > 0 ? args.virtualWidth : 1024;
        if (height_ <= 0) height_ = args.virtualHeight > 0 ? args.virtualHeight : 768;

        CreateDeviceResources(args);

        CNA::Logger::Info(
            "D3D9 renderer initialised (" + std::to_string(width_) + "x" +
                std::to_string(height_) + "), VertexShaderVersion=" +
                FormatHr(caps_.VertexShaderVersion) + " PixelShaderVersion=" +
                FormatHr(caps_.PixelShaderVersion),
            CNA::LogCategory::RENDER);
    }

    DirectX9Renderer::~DirectX9Renderer() = default;

    void DirectX9Renderer::EnsureRenderReadyEXT() const
    {
        ThrowIfDeviceLost();
        if (unsafeRenderStateMask_ != 0)
        {
            throw std::runtime_error(
                "D3D9 rendering is blocked because a prior checked state or target operation "
                "failed; reapply the affected complete state or render target transition first");
        }
        BeginSceneEXT();
    }

    void DirectX9Renderer::BeginSceneEXT() const
    {
        if (sceneOpen_) return;
        const HRESULT hr = device_->BeginScene();
        // A device lost since the last poll: draws are no-ops until recovery, as they are natively.
        if (hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET) return;
        if (FAILED(hr))
            throw std::runtime_error("D3D9 BeginScene failed, hr=" + FormatHr(hr));
        sceneOpen_ = true;
    }

    void DirectX9Renderer::EndSceneEXT()
    {
        if (!sceneOpen_) return;
        sceneOpen_ = false;
        const HRESULT hr = device_->EndScene();
        if (FAILED(hr) && hr != D3DERR_DEVICELOST && hr != D3DERR_DEVICENOTRESET)
            CNA::Logger::Warn("D3D9 EndScene failed, hr=" + FormatHr(hr), CNA::LogCategory::RENDER);
    }

    void DirectX9Renderer::InjectNextNativeFailureEXT(D3D9NativeOperationEXT operation,
                                                          HRESULT result)
    {
        if (!FAILED(result))
            throw std::invalid_argument("D3D9 native failure injection requires a failing HRESULT");
        nativeFailureInjection_ = {true, operation, result};
    }

    void DirectX9Renderer::ClearNativeFailureInjectionEXT()
    {
        nativeFailureInjection_.active = false;
    }

    bool DirectX9Renderer::HasNativeFailureInjectionEXT() const
    {
        return nativeFailureInjection_.active;
    }

    std::uint64_t DirectX9Renderer::GetNativeCallCountEXT(
        D3D9NativeOperationEXT operation) const
    {
        return nativeCallCounts_[NativeOperationIndex(operation)];
    }

    HRESULT DirectX9Renderer::TakeInjectedResultEXT(D3D9NativeOperationEXT operation)
    {
        if (!nativeFailureInjection_.active || nativeFailureInjection_.operation != operation)
            return D3D_OK;

        nativeFailureInjection_.active = false;
        return nativeFailureInjection_.result;
    }

    void DirectX9Renderer::MarkStateUnsafeEXT(unsigned int safetyBit)
    {
        unsafeRenderStateMask_ |= safetyBit;
    }

    void DirectX9Renderer::MarkStateKnownEXT(unsigned int safetyBit)
    {
        unsafeRenderStateMask_ &= ~safetyBit;
    }

    void DirectX9Renderer::MarkDeviceLostFromScopedFailureEXT()
    {
        if (deviceLost_) return;
        deviceLost_ = true;
        if (deviceEventCallback_) deviceEventCallback_(RendererDeviceEvent::Lost);
    }

    [[noreturn]] void DirectX9Renderer::ThrowScopedFailureEXT(
        const char* operation, HRESULT hr, const std::string& detail)
    {
        std::string message = std::string("D3D9 ") + operation + " failed: " + DescribeHr(hr);
        if (!detail.empty()) message += " (" + detail + ")";

        // Device loss is not an internal rendering error.  Preserve the existing D9-34 lifecycle:
        // transition once to Lost, let Present()/TestCooperativeLevel drive Reset, and reject work
        // in the interval through the established DeviceLostException surface.
        if (hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET)
        {
            MarkDeviceLostFromScopedFailureEXT();
            throw Microsoft::Xna::Framework::Graphics::DeviceLostException(message);
        }

        if (hr == D3DERR_OUTOFVIDEOMEMORY || hr == E_OUTOFMEMORY)
            message += " [resource allocation failure]";

        // One authoritative diagnostic at the native-operation boundary; callers receive the same
        // message in the exception and deliberately do not log it again.
        CNA::Logger::Error(message, CNA::LogCategory::GPU);
        throw std::runtime_error(message);
    }

    void DirectX9Renderer::SetRenderStateCheckedEXT(
        D3DRENDERSTATETYPE state, DWORD value, unsigned int safetyBit, const char* context)
    {
        ThrowIfDeviceLost();
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::SetRenderState);
        if (SUCCEEDED(hr))
        {
            ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::SetRenderState)];
            hr = device_->SetRenderState(state, value);
        }
        if (FAILED(hr))
        {
            MarkStateUnsafeEXT(safetyBit);
            ThrowScopedFailureEXT("IDirect3DDevice9::SetRenderState", hr, context);
        }
    }

    void DirectX9Renderer::SetViewportCheckedEXT(
        const D3DVIEWPORT9& viewport, unsigned int safetyBit, const char* context)
    {
        ThrowIfDeviceLost();
        const HRESULT hr = InvokeSetViewportEXT(viewport);
        if (FAILED(hr))
        {
            MarkStateUnsafeEXT(safetyBit);
            ThrowScopedFailureEXT("IDirect3DDevice9::SetViewport", hr, context);
        }
    }

    void DirectX9Renderer::SetScissorRectCheckedEXT(
        const RECT& rect, unsigned int safetyBit, const char* context)
    {
        ThrowIfDeviceLost();
        const HRESULT hr = InvokeSetScissorRectEXT(rect);
        if (FAILED(hr))
        {
            MarkStateUnsafeEXT(safetyBit);
            ThrowScopedFailureEXT("IDirect3DDevice9::SetScissorRect", hr, context);
        }
    }

    HRESULT DirectX9Renderer::InvokeSetRenderTargetEXT(DWORD slot, IDirect3DSurface9* surface)
    {
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::SetRenderTarget);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::SetRenderTarget)];
        return device_->SetRenderTarget(slot, surface);
    }

    HRESULT DirectX9Renderer::InvokeSetDepthStencilSurfaceEXT(IDirect3DSurface9* surface)
    {
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::SetDepthStencilSurface);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::SetDepthStencilSurface)];
        return device_->SetDepthStencilSurface(surface);
    }

    HRESULT DirectX9Renderer::InvokeGetRenderTargetEXT(DWORD slot, IDirect3DSurface9** surface)
    {
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::GetRenderTarget);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::GetRenderTarget)];
        return device_->GetRenderTarget(slot, surface);
    }

    HRESULT DirectX9Renderer::InvokeGetDepthStencilSurfaceEXT(IDirect3DSurface9** surface)
    {
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::GetDepthStencilSurface);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::GetDepthStencilSurface)];
        return device_->GetDepthStencilSurface(surface);
    }

    HRESULT DirectX9Renderer::InvokeGetBackBufferEXT(IDirect3DSurface9** surface)
    {
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::GetBackBuffer);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::GetBackBuffer)];
        return device_->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, surface);
    }

    HRESULT DirectX9Renderer::InvokeSetViewportEXT(const D3DVIEWPORT9& viewport)
    {
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::SetViewport);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::SetViewport)];
        return device_->SetViewport(&viewport);
    }

    HRESULT DirectX9Renderer::InvokeSetScissorRectEXT(const RECT& rect)
    {
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::SetScissorRect);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::SetScissorRect)];
        return device_->SetScissorRect(&rect);
    }

    HRESULT DirectX9Renderer::InvokeCreateDepthStencilSurfaceEXT(
        UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE multiSample, DWORD quality,
        BOOL discard, IDirect3DSurface9** surface)
    {
        if (surface) *surface = nullptr;
        HRESULT hr = TakeInjectedResultEXT(D3D9NativeOperationEXT::CreateDepthStencilSurface);
        if (FAILED(hr)) return hr;
        ++nativeCallCounts_[NativeOperationIndex(D3D9NativeOperationEXT::CreateDepthStencilSurface)];
        return device_->CreateDepthStencilSurface(width, height, format, multiSample, quality, discard,
                                                   surface, nullptr);
    }

    D3DPRESENT_PARAMETERS DirectX9Renderer::BuildPresentParameters() const
    {
        D3DPRESENT_PARAMETERS pp{};
        pp.Windowed = !isFullScreen_ || fullscreenUsesWindowedSwapChain_;
        pp.SwapEffect = D3DSWAPEFFECT_DISCARD;

        const D3DFORMAT requestedBackBufferFormat = SurfaceFormatToD3D9(backBufferFormatOrdinal_);
        // Fall back to Color's own format if the game requested something D3D9 has no equivalent
        // for (e.g. Bc7EXT as a back-buffer format would be nonsensical anyway) -- never silently
        // pick an arbitrary format, but a back buffer must exist to construct a device at all.
        // BackBufferDisplayFormatForD3D9() substitutes Color's own A8B8G8R8 for its
        // display-compatible A8R8G8B8 sibling -- a real, confirmed D3D9 swap-chain restriction,
        // not a texture-format concern (see that function's own doc comment).
        pp.BackBufferFormat = BackBufferDisplayFormatForD3D9(
            requestedBackBufferFormat != D3DFMT_UNKNOWN ? requestedBackBufferFormat : D3DFMT_A8B8G8R8);
        pp.BackBufferWidth = static_cast<UINT>(width_);
        pp.BackBufferHeight = static_cast<UINT>(height_);
        pp.BackBufferCount = 1;

        pp.hDeviceWindow = hwnd_;

        if (HasDepthBuffer(depthStencilFormatOrdinal_))
        {
            pp.EnableAutoDepthStencil = TRUE;
            pp.AutoDepthStencilFormat = DepthFormatToD3D9(depthStencilFormatOrdinal_);
        }
        else
        {
            pp.EnableAutoDepthStencil = FALSE;
        }

        // Mirrors GraphicsDevice.cpp's own toSwapInterval() convention (0=immediate, 1=one/default,
        // 2=two vertical retraces).
        switch (swapInterval_)
        {
            case 0:  pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE; break;
            case 2:
                // D3DPRESENT_INTERVAL_TWO is optional and is invalid for a windowed swap chain.
                // XNA still retains the requested PresentInterval in PresentationParameters,
                // while the native presentation mode falls back to the universally available
                // one-vblank interval instead of making Reset fail with D3DERR_INVALIDCALL.
                pp.PresentationInterval =
                    !pp.Windowed &&
                            (caps_.PresentationIntervals & D3DPRESENT_INTERVAL_TWO) != 0
                        ? D3DPRESENT_INTERVAL_TWO
                        : D3DPRESENT_INTERVAL_ONE;
                break;
            default: pp.PresentationInterval = D3DPRESENT_INTERVAL_ONE; break;
        }

        return pp;
    }

    HRESULT DirectX9Renderer::ResetDeviceWithPresentationFallbackEXT(
        D3DPRESENT_PARAMETERS& parameters)
    {
        EndSceneEXT();
        HRESULT hr = device_->Reset(&parameters);
        if (SUCCEEDED(hr) || parameters.Windowed || !isFullScreen_)
            return hr;

        // GraphicsDevice has already asked the platform window for exclusive fullscreen. On a
        // nested/virtual display SDL may truthfully fall back to desktop fullscreen while D3D9's
        // independent display-mode switch is unavailable. Keep the public XNA request intact and
        // retry only the native swap chain in windowed mode; real Windows hardware still takes the
        // exclusive path whenever its first Reset succeeds.
        parameters.Windowed = TRUE;
        hr = device_->Reset(&parameters);
        if (SUCCEEDED(hr))
            fullscreenUsesWindowedSwapChain_ = true;
        return hr;
    }

    void DirectX9Renderer::CreateDeviceResources(const GraphicsRendererCreateArgs&)
    {
        // design decision 2: plain Direct3DCreate9, not D3D9Ex. Direct3DCreate9 returns an
        // already-AddRef'd pointer (unlike CreateDevice-style out-params) -- ComPtr::Attach is the
        // correct adoption method, not an assignment (which would AddRef a second time and leak).
        d3d9_.Attach(Direct3DCreate9(D3D_SDK_VERSION));
        if (!d3d9_)
            throw std::runtime_error("Direct3DCreate9 failed");

        D3DCAPS9 preCreateCaps{};
        HRESULT hr = d3d9_->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &preCreateCaps);
        if (FAILED(hr))
            throw std::runtime_error("IDirect3D9::GetDeviceCaps failed, hr=" + FormatHr(hr));

        // A real D3D9-era device might lack hardware T&L (e.g. an old integrated GPU) -- query
        // before assuming hardware vertex processing is available, rather than hardcoding it.
        const DWORD vertexProcessingFlags = (preCreateCaps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT)
            ? D3DCREATE_HARDWARE_VERTEXPROCESSING
            : D3DCREATE_SOFTWARE_VERTEXPROCESSING;

        // BuildPresentParameters needs PresentationIntervals even before the device exists so an
        // initial PresentInterval::Two request can be normalized to a supported native interval.
        caps_ = preCreateCaps;
        D3DPRESENT_PARAMETERS pp = BuildPresentParameters();

        hr = d3d9_->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd_, vertexProcessingFlags,
                                  &pp, device_.ReleaseAndGetAddressOf());
        if (FAILED(hr))
            throw std::runtime_error("IDirect3D9::CreateDevice failed, hr=" + FormatHr(hr));

        hr = device_->GetDeviceCaps(&caps_);
        if (FAILED(hr))
            throw std::runtime_error("IDirect3DDevice9::GetDeviceCaps failed, hr=" + FormatHr(hr));

        // D9-32: enforce the profile floor at construction -- a specific, named diagnostic
        // (matching XNA's own NoSuitableGraphicsDeviceException) instead of a deferred
        // shader-creation failure much later. This checks only the shader-model floor XNA itself
        // documents for HiDef (vs_3_0/ps_3_0) -- the FULL Reach/HiDef capability table (texture
        // size limits, NPOT restrictions, instancing, MRT count, render-target/back-buffer format
        // whitelists, MSAA levels, ...) is D9-100's job (Phase D9-10, "a research task as much as
        // a coding one"), not invented here. Reach itself has no floor to check against on this
        // machine -- every real D3D9 device already exceeds vs_2_0/ps_2_0.
        using Microsoft::Xna::Framework::Graphics::GraphicsProfile;
        using Microsoft::Xna::Framework::Graphics::NoSuitableGraphicsDeviceException;
        if (static_cast<GraphicsProfile>(graphicsProfileOrdinal_) == GraphicsProfile::HiDef)
        {
            if (caps_.VertexShaderVersion < static_cast<DWORD>(D3DVS_VERSION(3, 0)) ||
                caps_.PixelShaderVersion < static_cast<DWORD>(D3DPS_VERSION(3, 0)))
            {
                throw NoSuitableGraphicsDeviceException(
                    "GraphicsProfile::HiDef requires vs_3_0/ps_3_0 -- this device reports "
                    "VertexShaderVersion=" + FormatHr(caps_.VertexShaderVersion) +
                    " PixelShaderVersion=" + FormatHr(caps_.PixelShaderVersion));
            }
        }

        CacheDefaultDepthStencilSurfaceEXT();
    }

    void DirectX9Renderer::EnsureDeviceSize()
    {
        // Recovery owns all native work after a failed Reset. Presentation setters may
        // update their pending parameters, but must not restore state on a lost device.
        if (deviceLost_) return;
        const auto drawableSize = surface_.GetDrawableSize();
        const int w = drawableSize.width;
        const int h = drawableSize.height;
        if (w <= 0 || h <= 0) return;

        const bool sizeChanged = (w != width_ || h != height_);
        if (!sizeChanged && !presentationDirty_) return;

        const int previousWidth = width_;
        const int previousHeight = height_;
        width_ = w;
        height_ = h;

        // D9-53 fix (found while wiring up render targets): Reset() genuinely fails/misbehaves if
        // any D3DPOOL_DEFAULT resource (a dynamic vertex/index buffer, a render target) is still
        // allocated -- this app-initiated resize path was calling Reset() directly without ever
        // releasing them, unlike PerformResetRecovery()'s own identical release loop. Each resource
        // recreates lazily on its own next use, same as the device-lost path.
        for (ID3D9DefaultPoolResourceEXT* resource : defaultPoolResources_)
        {
            resource->ReleaseDefaultPoolResourceEXT();
        }
        // D9-53 fix (found the hard way via DXVK's own "Device reset failed because device still
        // has alive losable resources" warning): a cached ComPtr<IDirect3DSurface9> obtained via
        // GetDepthStencilSurface()/GetBackBuffer() counts as an app-held reference to a losable
        // resource -- Reset() genuinely fails while one is still alive, a real, well-known D3D9
        // gotcha, not a DXVK quirk. Must release before Reset(), re-cache after (CacheDefault...()
        // below already does the re-cache half).
        defaultDepthStencilSurface_.Reset();

        D3DPRESENT_PARAMETERS pp = BuildPresentParameters();
        HRESULT hr = ResetDeviceWithPresentationFallbackEXT(pp);
        if (FAILED(hr))
        {
            // Even INVALIDCALL leaves D3D9 unusable after Reset: only Reset,
            // TestCooperativeLevel and Release are permitted until recovery succeeds.
            // Keeping the previous dimensions does not preserve a usable backbuffer.
            width_ = previousWidth;
            height_ = previousHeight;
            presentationDirty_ = true;
            MarkDeviceLostFromScopedFailureEXT();
            CNA::Logger::Warn(
                "D3D9 Reset (resize to " + std::to_string(w) + "x" + std::to_string(h) +
                    ") failed, hr=" + FormatHr(hr) + " -- device lost, awaiting reset recovery",
                CNA::LogCategory::RENDER);
            return;
        }
        presentationDirty_ = false;

        // Reset() invalidates the device's own render-state defaults (e.g. the viewport) --
        // restore what GraphicsDevice itself does not proactively re-push after a resize.
        RestorePresentationViewportEXT();
        CacheDefaultDepthStencilSurfaceEXT();
        // Reset() always reverts the active render target to the (new) back buffer -- any
        // previously-bound custom render target is no longer genuinely active, and its own
        // D3DPOOL_DEFAULT resources were just released above anyway.
        currentCustomRT_ = nullptr;
        currentCustomCubeRT_ = nullptr;
        mrtTargets_.clear();
        mrtCubes_.clear();
        activeDepthStencilFormatOrdinal_ = depthStencilFormatOrdinal_;
        // GraphicsDevice caches object identity; the native Reset has discarded their values.
        if (deviceEventCallback_) deviceEventCallback_(RendererDeviceEvent::StateInvalidated);
    }

    void DirectX9Renderer::OnSurfaceChanged(const RendererSurfaceInfo& surface)
    {
        surface_.Update(surface);
    }

    void DirectX9Renderer::UpdatePresentationFormatEXT(int backBufferFormat, int depthStencilFormat,
                                                           bool isFullScreen)
    {
        if (backBufferFormat == backBufferFormatOrdinal_ &&
            depthStencilFormat == depthStencilFormatOrdinal_ &&
            isFullScreen == isFullScreen_)
        {
            return;
        }

        backBufferFormatOrdinal_ = backBufferFormat;
        depthStencilFormatOrdinal_ = depthStencilFormat;
        if (isFullScreen != isFullScreen_)
            fullscreenUsesWindowedSwapChain_ = false;
        isFullScreen_ = isFullScreen;
        presentationDirty_ = true;
        // D9-64 fix: apply immediately rather than deferring to the next Present(). A game (or
        // test) that draws depth/stencil-dependent content on the very first frame, before ever
        // presenting, must see the newly-requested format take effect right away -- deferring left
        // Clear() calls against a stale (often absent) depth-stencil surface failing with
        // D3DERR_INVALIDCALL on that first frame. IGraphicsRenderer::UpdatePresentationFormatEXT()'s
        // own contract only requires applying "on the next natural resize/reset point", not
        // specifically Present() -- EnsureDeviceSize() IS that reset point, just invoked eagerly
        // here instead of lazily. device_ is already constructed by the time this is reachable (see
        // this method's own call site, GraphicsDevice::Reset()).
        EnsureDeviceSize();
    }

    void DirectX9Renderer::RegisterDefaultPoolResourceEXT(ID3D9DefaultPoolResourceEXT* resource)
    {
        defaultPoolResources_.push_back(resource);
    }

    void DirectX9Renderer::UnregisterDefaultPoolResourceEXT(ID3D9DefaultPoolResourceEXT* resource)
    {
        std::erase(defaultPoolResources_, resource);
    }

    void DirectX9Renderer::PerformResetRecovery()
    {
        if (deviceEventCallback_) deviceEventCallback_(RendererDeviceEvent::Resetting);

        // D3DPOOL_MANAGED user resources (D9-4's own spike already confirmed these survive Reset()
        // untouched, with no re-upload) need no action here. D3DPOOL_DEFAULT resources (D9-40's
        // dynamic vertex/index buffers) must be released before Reset() -- each one recreates its
        // own object lazily the next time it is actually used (real XNA/D3D9 behavior: a DYNAMIC
        // VertexBuffer's content does not survive DeviceReset; a game is expected to re-fill it).
        for (ID3D9DefaultPoolResourceEXT* resource : defaultPoolResources_)
        {
            resource->ReleaseDefaultPoolResourceEXT();
        }
        // D9-53 fix: see EnsureDeviceSize()'s identical line -- a cached ComPtr<IDirect3DSurface9>
        // from GetDepthStencilSurface() is itself an app-held reference to a losable resource and
        // must be released before Reset() too, not just the registered D3DPOOL_DEFAULT resources.
        defaultDepthStencilSurface_.Reset();

        // A failed resize retains the previous usable dimensions, but a later recovery must
        // target the current surface rather than repeatedly resetting the obsolete backbuffer.
        const int previousWidth = width_, previousHeight = height_;
        const auto drawableSize = surface_.GetDrawableSize();
        if (drawableSize.width > 0 && drawableSize.height > 0)
        {
            width_ = drawableSize.width;
            height_ = drawableSize.height;
        }
        D3DPRESENT_PARAMETERS pp = BuildPresentParameters();
        HRESULT hr = ResetDeviceWithPresentationFallbackEXT(pp);
        if (FAILED(hr))
        {
            // Reset() can itself fail (genuinely still lost, or a real error) -- stay in the lost
            // state and let the next draw gate or Present() retry, matching XNA's resilience (a real
            // game keeps running frames while the device is lost, rather than crashing).
            width_ = previousWidth;
            height_ = previousHeight;
            return;
        }

        // A successful Reset restores a usable native device.  Clear the Lost gate before the
        // checked viewport/default-surface restoration calls; the public Reset event still fires
        // only after those calls complete below.
        deviceLost_ = false;
        simulatedDeviceLoss_ = false;
        presentationDirty_ = false;
        RestorePresentationViewportEXT();
        CacheDefaultDepthStencilSurfaceEXT();
        // Same reasoning as EnsureDeviceSize()'s identical line: Reset() always reverts to the back
        // buffer, and any previously-bound custom render target's D3DPOOL_DEFAULT resources were
        // just released above.
        currentCustomRT_ = nullptr;
        currentCustomCubeRT_ = nullptr;
        mrtTargets_.clear();
        mrtCubes_.clear();
        activeDepthStencilFormatOrdinal_ = depthStencilFormatOrdinal_;
        if (deviceEventCallback_) deviceEventCallback_(RendererDeviceEvent::Reset);
    }

    void DirectX9Renderer::PollDeviceLost()
    {
        if (simulatedDeviceLoss_) return;
        HRESULT hr = device_->TestCooperativeLevel();
        if (hr == D3DERR_DEVICENOTRESET || hr == D3D_OK)
        {
            PerformResetRecovery();
        }
        // D3DERR_DEVICELOST (still lost) or any other result: nothing more to do this frame:
        // deviceLost_ stays true; the next draw gate or Present() polls again.
    }

    bool DirectX9Renderer::TryBeginDrawEXT()
    {
        if (deviceLost_)
            PollDeviceLost();
        if (deviceLost_)
            return false;

        const HRESULT status = device_->TestCooperativeLevel();
        if (status == D3DERR_DEVICELOST || status == D3DERR_DEVICENOTRESET)
        {
            MarkDeviceLostFromScopedFailureEXT();
            if (status == D3DERR_DEVICENOTRESET)
                PollDeviceLost();
            return false;
        }
        EnsureDeviceSize();
        return !deviceLost_ && !presentationDirty_;
    }

    void DirectX9Renderer::ThrowIfDeviceLost() const
    {
        if (deviceLost_)
        {
            throw Microsoft::Xna::Framework::Graphics::DeviceLostException();
        }
    }

    void DirectX9Renderer::GetLogicalSizeEXT(int& width, int& height) const
    {
        const float density = surface_.GetDisplayScale() > 0.0f ? surface_.GetDisplayScale() : 1.0f;
        const auto drawable = surface_.GetDrawableSize();
        const int clientWidth = static_cast<int>(std::lround(drawable.width / density));
        const int clientHeight = static_cast<int>(std::lround(drawable.height / density));
        width = clientWidth > 0 ? clientWidth : width_;
        height = clientHeight > 0 ? clientHeight : height_;
        const auto mode = static_cast<CnaPresentationMode>(presentationMode_);
        if (virtualHeight_ <= 0 || mode == CnaPresentationMode::NativeBackBuffer) return;
        if (mode == CnaPresentationMode::FixedHeightDynamicWidth && height > 0)
            width = static_cast<int>(static_cast<double>(width) * virtualHeight_ / height + 0.5);
        else if (virtualWidth_ > 0)
            width = virtualWidth_;
        height = virtualHeight_;
    }

    void DirectX9Renderer::GetViewportSize(int& width, int& height)
    {
        GetLogicalSizeEXT(width, height);
    }

    void DirectX9Renderer::GetPresentedRectEXT(int& x, int& y, int& width, int& height) const
    {
        x = y = 0;
        width = std::max(0, width_);
        height = std::max(0, height_);
        const auto mode = static_cast<CnaPresentationMode>(presentationMode_);
        if (width <= 0 || height <= 0 || virtualWidth_ <= 0 || virtualHeight_ <= 0 ||
            (mode != CnaPresentationMode::Letterbox && mode != CnaPresentationMode::Overscan))
            return;
        const double sx = static_cast<double>(width_) / virtualWidth_;
        const double sy = static_cast<double>(height_) / virtualHeight_;
        const double scale = mode == CnaPresentationMode::Overscan ? std::max(sx, sy) : std::min(sx, sy);
        width = static_cast<int>(std::lround(virtualWidth_ * scale));
        height = static_cast<int>(std::lround(virtualHeight_ * scale));
        x = static_cast<int>(std::lround((width_ - virtualWidth_ * scale) * 0.5));
        y = static_cast<int>(std::lround((height_ - virtualHeight_ * scale) * 0.5));
    }

    void DirectX9Renderer::GetDefaultViewportRect(int& x, int& y, int& width, int& height)
    {
        GetPresentedRectEXT(x, y, width, height);
    }

    void DirectX9Renderer::RestorePresentationViewportEXT()
    {
        int x, y, width, height;
        GetPresentedRectEXT(x, y, width, height);
        SetViewport(x, y, width, height, 0.0f, 1.0f);
    }

    bool DirectX9Renderer::TransformWindowToLogical(float windowX, float windowY,
                                                   float& logX, float& logY) const
    {
        int x, y, width, height, logicalWidth, logicalHeight;
        GetPresentedRectEXT(x, y, width, height);
        GetLogicalSizeEXT(logicalWidth, logicalHeight);
        const float density = surface_.GetDisplayScale();
        if (density <= 0 || width <= 0 || height <= 0 || logicalWidth <= 0 || logicalHeight <= 0)
            return false;
        logX = (windowX * density - x) * logicalWidth / width;
        logY = (windowY * density - y) * logicalHeight / height;
        return true;
    }

    bool DirectX9Renderer::TransformLogicalToWindow(float logX, float logY,
                                                   float& windowX, float& windowY) const
    {
        int x, y, width, height, logicalWidth, logicalHeight;
        GetPresentedRectEXT(x, y, width, height);
        GetLogicalSizeEXT(logicalWidth, logicalHeight);
        const float density = surface_.GetDisplayScale();
        if (density <= 0 || width <= 0 || height <= 0 || logicalWidth <= 0 || logicalHeight <= 0)
            return false;
        windowX = (x + logX * width / logicalWidth) / density;
        windowY = (y + logY * height / logicalHeight) / density;
        return true;
    }

    void DirectX9Renderer::SetVirtualResolution(int width, int height)
    {
        virtualWidth_ = width;
        virtualHeight_ = height;
    }

    void DirectX9Renderer::SetPresentationMode(int mode)
    {
        presentationMode_ = mode;
    }

    HRESULT DirectX9Renderer::ClearWholeTargetEXT(DWORD flags, D3DCOLOR color, float depth, DWORD stencil)
    {
        // XNA's Clear covers the whole render target; Direct3D 9's is bounded by the viewport and
        // by an enabled scissor rectangle, so both are lifted for the clear and restored afterwards
        // (XNA itself expands the viewport and disables scissoring around its Clear).
        DWORD scissor = FALSE;
        device_->GetRenderState(D3DRS_SCISSORTESTENABLE, &scissor);
        if (scissor) device_->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        D3DVIEWPORT9 saved{};
        bool restoreViewport = false;
        ComPtr<IDirect3DSurface9> target;
        D3DSURFACE_DESC desc{};
        if (SUCCEEDED(device_->GetViewport(&saved)) &&
            SUCCEEDED(device_->GetRenderTarget(0, target.GetAddressOf())) && target &&
            SUCCEEDED(target->GetDesc(&desc)) &&
            (saved.X != 0 || saved.Y != 0 || saved.Width != desc.Width || saved.Height != desc.Height))
        {
            D3DVIEWPORT9 whole{};
            whole.Width = desc.Width;
            whole.Height = desc.Height;
            whole.MinZ = 0.0f;
            whole.MaxZ = 1.0f;
            restoreViewport = SUCCEEDED(device_->SetViewport(&whole));
        }
        const HRESULT hr = device_->Clear(0, nullptr, flags, color, depth, stencil);
        if (restoreViewport) device_->SetViewport(&saved);
        if (scissor) device_->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
        return hr;
    }

    namespace
    {
        bool ClearFloatAttachments(IDirect3DDevice9* device, float r, float g, float b, float a)
        {
            bool hasFloat = false;
            for (DWORD slot = 0; slot < 4; ++slot)
            {
                ComPtr<IDirect3DSurface9> surface;
                D3DSURFACE_DESC desc{};
                if (FAILED(device->GetRenderTarget(slot, surface.GetAddressOf())) || !surface ||
                    FAILED(surface->GetDesc(&desc))) continue;
                hasFloat |= desc.Format == D3DFMT_R16F || desc.Format == D3DFMT_G16R16F ||
                    desc.Format == D3DFMT_A16B16G16R16F || desc.Format == D3DFMT_R32F ||
                    desc.Format == D3DFMT_G32R32F || desc.Format == D3DFMT_A32B32G32R32F;
            }
            if (!hasFloat) return false;
            ComPtr<IDirect3DSurface9> target;
            D3DSURFACE_DESC desc{};
            HRESULT hr = device->GetRenderTarget(0, target.GetAddressOf());
            if (SUCCEEDED(hr)) hr = target->GetDesc(&desc);
            if (FAILED(hr)) throw std::runtime_error("D3D9 float clear: target description failed");
            ComPtr<IDirect3DStateBlock9> saved;
            hr = device->CreateStateBlock(D3DSBT_ALL, saved.GetAddressOf());
            if (FAILED(hr)) throw std::runtime_error("D3D9 float clear: state capture failed");
            // ps_2_0: mov oC0,c0; mov oC1,c0; mov oC2,c0; mov oC3,c0; end.
            // D3D9 Clear takes D3DCOLOR, so a constant shader supplies CNAEXT's raw float value.
            static constexpr DWORD code[]{
                0xffff0200, 0x02000001, 0x800f0800, 0xa0e40000,
                0x02000001, 0x800f0801, 0xa0e40000,
                0x02000001, 0x800f0802, 0xa0e40000,
                0x02000001, 0x800f0803, 0xa0e40000, 0x0000ffff};
            ComPtr<IDirect3DPixelShader9> shader;
            hr = device->CreatePixelShader(code, shader.GetAddressOf());
            auto checked = [&](HRESULT result) { if (SUCCEEDED(hr)) hr = result; };
            checked(device->SetVertexShader(nullptr));
            checked(device->SetPixelShader(shader.Get()));
            checked(device->SetFVF(D3DFVF_XYZRHW));
            const float value[]{r, g, b, a};
            checked(device->SetPixelShaderConstantF(0, value, 1));
            const D3DVIEWPORT9 viewport{0, 0, desc.Width, desc.Height, 0.0f, 1.0f};
            checked(device->SetViewport(&viewport));
            checked(device->SetStreamSourceFreq(0, 1));
            checked(device->SetRenderState(D3DRS_ZENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_STENCILENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE));
            checked(device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID));
            checked(device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0));
            checked(device->SetRenderState(D3DRS_FOGENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE));
            checked(device->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE));
            checked(device->SetRenderState(D3DRS_MULTISAMPLEMASK, 0xffffffff));
            for (const auto state : {D3DRS_COLORWRITEENABLE, D3DRS_COLORWRITEENABLE1,
                                     D3DRS_COLORWRITEENABLE2, D3DRS_COLORWRITEENABLE3})
                checked(device->SetRenderState(state, 15));
            const float right = static_cast<float>(desc.Width) - 0.5f;
            const float bottom = static_cast<float>(desc.Height) - 0.5f;
            const float quad[][4]{{-0.5f,-0.5f,0,1}, {right,-0.5f,0,1},
                                  {-0.5f,bottom,0,1}, {right,bottom,0,1}};
            // The caller's EnsureRenderReadyEXT() has the scene open.
            if (SUCCEEDED(hr))
                hr = device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(quad[0]));
            const HRESULT restored = saved->Apply();
            if (FAILED(hr) || FAILED(restored))
                throw std::runtime_error("D3D9 float clear failed, hr=" +
                    FormatHr(FAILED(hr) ? hr : restored));
            return true;
        }
    }

    void DirectX9Renderer::Clear(float r, float g, float b, float a)
    {
        EnsureRenderReadyEXT();
        if (ClearFloatAttachments(device_.Get(), r, g, b, a)) return;
        HRESULT hr = ClearWholeTargetEXT(D3DCLEAR_TARGET, SaturatedColorValue(r, g, b, a), 1.0f, 0);
        if (FAILED(hr))
            throw std::runtime_error("D3D9 Clear failed, hr=" + FormatHr(hr));
    }

    void DirectX9Renderer::DiscardRenderTargetColorsEXT(
        unsigned int colorSlots, float r, float g, float b, float a)
    {
        EnsureRenderReadyEXT();
        // Refresh ClearDirtyBuffers IL_0068-00d1 uses ColorFill on each bound face surface.
        // ColorFill ignores viewport/scissor/write masks and never changes the bound set.
        for (unsigned int slot = 0; slot < 4; ++slot)
        {
            if ((colorSlots & (1u << slot)) == 0) continue;
            ComPtr<IDirect3DSurface9> surface;
            HRESULT hr = device_->GetRenderTarget(slot, surface.GetAddressOf());
            if (SUCCEEDED(hr))
                hr = device_->ColorFill(surface.Get(), nullptr, SaturatedColorValue(r, g, b, a));
            if (FAILED(hr))
                throw std::runtime_error("D3D9 attachment discard failed, hr=" + FormatHr(hr));
        }
    }

    void DirectX9Renderer::Present()
    {
        if (deviceLost_)
        {
            // Real XNA resilience: keep polling: do not resize/present/throw while recovering.
            PollDeviceLost();
            return;
        }

        EnsureDeviceSize();
        if (deviceLost_) return;

        EndSceneEXT();
        HRESULT hr = device_->Present(nullptr, nullptr, nullptr, nullptr);
        if (hr == D3DERR_DEVICELOST)
        {
            deviceLost_ = true;
            if (deviceEventCallback_) deviceEventCallback_(RendererDeviceEvent::Lost);
            return;
        }
        if (FAILED(hr))
            throw std::runtime_error("D3D9 Present failed, hr=" + FormatHr(hr));
    }

    bool DirectX9Renderer::PresentRegionEXT(const RendererPresentRegionEXT& region)
    {
        if (deviceLost_)
        {
            PollDeviceLost();
            return true; // Same no-submit recovery policy as ordinary Present().
        }
        EnsureDeviceSize();
        if (deviceLost_) return true;
        EndSceneEXT();

        D3DPRESENT_PARAMETERS parameters=BuildPresentParameters();
        if (!parameters.Windowed) return false;
        HWND target=nullptr;
        if (region.overrideWindowHandle!=0)
        {
            CNA::Platform::Win32NativeWindow native;
            if (!CNA::Platform::TryGetWin32(region.targetNativeHandle,native)) return false;
            target=static_cast<HWND>(native.hwnd);
        }

        // Refresh GraphicsDevice.Present public IL_0014-0082 and core IL_0086-0098:
        // source/destination RECTs and native HWND reach D3D9 unchanged.
        // Our implicit DISCARD chain forbids non-null RECTs. Stage into a COPY chain;
        // keep ordinary Present and the device's requested swap-chain policy intact.
        ComPtr<IDirect3DSurface9> source,staging;
        ComPtr<IDirect3DSwapChain9> chain;
        D3DSURFACE_DESC description{};
        auto checked=[this](HRESULT hr,const char* operation) {
            if (hr==D3DERR_DEVICELOST)
            {
                deviceLost_=true;
                if (deviceEventCallback_) deviceEventCallback_(RendererDeviceEvent::Lost);
                return false;
            }
            if (FAILED(hr))
                throw std::runtime_error(std::string("D3D9 region ")+operation+" failed, hr="+FormatHr(hr));
            return true;
        };
        if (!checked(device_->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,source.GetAddressOf()),
                     "GetBackBuffer")) return true;
        if (!checked(source->GetDesc(&description),"GetDesc")) return true;
        int logicalWidth=0,logicalHeight=0,px=0,py=0,pw=0,ph=0;
        GetLogicalSizeEXT(logicalWidth,logicalHeight);
        GetPresentedRectEXT(px,py,pw,ph);
        if (logicalWidth<=0 || logicalHeight<=0 || px<0 || py<0 || pw<=0 || ph<=0 ||
            static_cast<std::int64_t>(px)+pw>description.Width ||
            static_cast<std::int64_t>(py)+ph>description.Height)
            return false; // An out-of-storage CNAEXT overscan image cannot be a native RECT copy.
        const bool nativeSize=px==0 && py==0 && pw==static_cast<int>(description.Width) &&
            ph==static_cast<int>(description.Height) && logicalWidth==pw && logicalHeight==ph;
        if (!nativeSize && description.MultiSampleType!=D3DMULTISAMPLE_NONE)
            return false; // A future MSAA logical-size conversion needs a separate equal-size resolve.
        // CNAEXT virtual-resolution pixels name the logical image, not the physical viewport.
        // Normalize it into the COPY chain once, then preserve the caller's native RECTs.
        parameters.BackBufferWidth=static_cast<UINT>(logicalWidth);
        parameters.BackBufferHeight=static_cast<UINT>(logicalHeight);
        parameters.BackBufferFormat=description.Format;
        parameters.BackBufferCount=1;
        parameters.SwapEffect=D3DSWAPEFFECT_COPY;
        parameters.MultiSampleType=D3DMULTISAMPLE_NONE;
        parameters.MultiSampleQuality=0;
        parameters.EnableAutoDepthStencil=FALSE;
        parameters.Flags=0;
        parameters.FullScreen_RefreshRateInHz=0;
        if (!checked(device_->CreateAdditionalSwapChain(&parameters,chain.GetAddressOf()),
                     "CreateAdditionalSwapChain")) return true;
        if (!checked(chain->GetBackBuffer(0,D3DBACKBUFFER_TYPE_MONO,staging.GetAddressOf()),
                     "GetBackBuffer(COPY)")) return true;
        // Equal-size transfer also resolves a multisampled native source before Present scales.
        // A single-sample virtual image is normalized with point sampling. StretchRect does not
        // alter the game's viewport/scissor or target bindings.
        const RECT logicalImage{px,py,px+pw,py+ph};
        if (!checked(device_->StretchRect(source.Get(),nativeSize ? nullptr : &logicalImage,
                                          staging.Get(),nullptr,nativeSize ? D3DTEXF_NONE : D3DTEXF_POINT),
                     "StretchRect")) return true;
        const RECT sourceRect{region.sourceX,region.sourceY,
                              region.sourceX+region.sourceWidth,region.sourceY+region.sourceHeight};
        const RECT destinationRect{region.destinationX,region.destinationY,
                                   region.destinationX+region.destinationWidth,
                                   region.destinationY+region.destinationHeight};
        checked(chain->Present(region.hasSourceRectangle ? &sourceRect : nullptr,
                               region.hasDestinationRectangle ? &destinationRect : nullptr,
                               target,nullptr,0),"Present(COPY)");
        // All COM temporaries die here, including error/lost paths. No new default-pool
        // references can block Reset. Consider caching only after pixel/reset qualification.
        return true;
    }

    void DirectX9Renderer::ClearColorAndDepth(float r, float g, float b, float a, float depth)
    {
        EnsureRenderReadyEXT();
        DWORD flags = D3DCLEAR_TARGET;
        if (HasDepthBuffer(activeDepthStencilFormatOrdinal_)) flags |= D3DCLEAR_ZBUFFER;
        HRESULT hr = ClearWholeTargetEXT(flags, SaturatedColorValue(r, g, b, a), depth, 0);
        if (FAILED(hr))
            throw std::runtime_error("D3D9 ClearColorAndDepth failed, hr=" + FormatHr(hr));
    }

    void DirectX9Renderer::ClearDepth(float depth)
    {
        EnsureRenderReadyEXT();
        if (!HasDepthBuffer(activeDepthStencilFormatOrdinal_)) return;
        HRESULT hr = ClearWholeTargetEXT(D3DCLEAR_ZBUFFER, 0, depth, 0);
        if (FAILED(hr))
            throw std::runtime_error("D3D9 ClearDepth failed, hr=" + FormatHr(hr));
    }

    void DirectX9Renderer::ClearStencil(int stencil)
    {
        EnsureRenderReadyEXT();
        if (!HasStencilBuffer(activeDepthStencilFormatOrdinal_)) return;
        HRESULT hr = ClearWholeTargetEXT(D3DCLEAR_STENCIL, 0, 1.0f, static_cast<DWORD>(stencil));
        if (FAILED(hr))
            throw std::runtime_error("D3D9 ClearStencil failed, hr=" + FormatHr(hr));
    }

    void DirectX9Renderer::ClearDepthAndStencil(float depth, int stencil)
    {
        EnsureRenderReadyEXT();
        if (!HasDepthBuffer(activeDepthStencilFormatOrdinal_)) return;
        DWORD flags = D3DCLEAR_ZBUFFER;
        if (HasStencilBuffer(activeDepthStencilFormatOrdinal_)) flags |= D3DCLEAR_STENCIL;
        HRESULT hr = ClearWholeTargetEXT(flags, 0, depth, static_cast<DWORD>(stencil));
        if (FAILED(hr))
            throw std::runtime_error("D3D9 ClearDepthAndStencil failed, hr=" + FormatHr(hr));
    }

    void DirectX9Renderer::ClearColorAndStencil(float r, float g, float b, float a, int stencil)
    {
        EnsureRenderReadyEXT();
        DWORD flags = D3DCLEAR_TARGET;
        if (HasStencilBuffer(activeDepthStencilFormatOrdinal_)) flags |= D3DCLEAR_STENCIL;
        HRESULT hr = ClearWholeTargetEXT(flags, SaturatedColorValue(r, g, b, a), 1.0f,
                                     static_cast<DWORD>(stencil));
        if (FAILED(hr))
            throw std::runtime_error("D3D9 ClearColorAndStencil failed, hr=" + FormatHr(hr));
    }

    void DirectX9Renderer::ClearColorDepthAndStencil(float r, float g, float b, float a,
                                                         float depth, int stencil)
    {
        EnsureRenderReadyEXT();
        DWORD flags = D3DCLEAR_TARGET;
        if (HasDepthBuffer(activeDepthStencilFormatOrdinal_)) flags |= D3DCLEAR_ZBUFFER;
        if (HasStencilBuffer(activeDepthStencilFormatOrdinal_)) flags |= D3DCLEAR_STENCIL;
        HRESULT hr = ClearWholeTargetEXT(flags, SaturatedColorValue(r, g, b, a), depth,
                                     static_cast<DWORD>(stencil));
        if (FAILED(hr))
            throw std::runtime_error("D3D9 ClearColorDepthAndStencil failed, hr=" + FormatHr(hr));
    }

    void DirectX9Renderer::ReadBackbuffer(int x, int y, int w, int h, uint8_t* pixels)
    {
        EnsureRenderReadyEXT();
        if (w <= 0 || h <= 0) return;

        ComPtr<IDirect3DSurface9> backBuffer;
        HRESULT hr = device_->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO,
                                             backBuffer.ReleaseAndGetAddressOf());
        if (FAILED(hr))
            throw std::runtime_error("ReadBackbuffer: GetBackBuffer failed, hr=" + FormatHr(hr));

        D3DSURFACE_DESC desc{};
        backBuffer->GetDesc(&desc);

        // Only the two channel-order layouts D9-20 actually maps to a SurfaceFormat are handled --
        // Color (A8B8G8R8, already R,G,B,A in memory -- no swizzle needed) and ColorBgraEXT
        // (A8R8G8B8, B,G,R,A in memory -- needs an R/B swap). A general D3DFORMAT-to-RGBA8
        // converter is future work, not needed by anything this plan has built yet.
        bool swapRB;
        if (desc.Format == D3DFMT_A8B8G8R8) swapRB = false;
        else if (desc.Format == D3DFMT_A8R8G8B8) swapRB = true;
        else
            throw std::runtime_error(
                "ReadBackbuffer: back-buffer D3DFORMAT not yet supported for readback (only "
                "SurfaceFormat::Color/ColorBgraEXT handled so far)");

        ComPtr<IDirect3DSurface9> sysmem;
        hr = device_->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format,
                                                   D3DPOOL_SYSTEMMEM,
                                                   sysmem.ReleaseAndGetAddressOf(), nullptr);
        if (FAILED(hr))
            throw std::runtime_error(
                "ReadBackbuffer: CreateOffscreenPlainSurface failed, hr=" + FormatHr(hr));

        hr = device_->GetRenderTargetData(backBuffer.Get(), sysmem.Get());
        if (FAILED(hr))
            throw std::runtime_error("ReadBackbuffer: GetRenderTargetData failed, hr=" + FormatHr(hr));

        D3DLOCKED_RECT locked{};
        hr = sysmem->LockRect(&locked, nullptr, D3DLOCK_READONLY);
        if (FAILED(hr))
            throw std::runtime_error("ReadBackbuffer: LockRect failed, hr=" + FormatHr(hr));

        const int srcW = static_cast<int>(desc.Width);
        const int srcH = static_cast<int>(desc.Height);
        for (int row = 0; row < h; ++row)
        {
            uint8_t* dst = pixels + static_cast<std::size_t>(row) * static_cast<std::size_t>(w) * 4;
            const int srcY = y + row;
            if (srcY < 0 || srcY >= srcH || x >= srcW)
            {
                std::memset(dst, 0, static_cast<std::size_t>(w) * 4);
                continue;
            }
            const int copyW = std::max(0, std::min(w, srcW - std::max(x, 0)));
            const int srcX = std::max(x, 0);
            const uint8_t* src = static_cast<const uint8_t*>(locked.pBits)
                                + static_cast<std::size_t>(srcY) * static_cast<std::size_t>(locked.Pitch)
                                + static_cast<std::size_t>(srcX) * 4;
            if (!swapRB)
            {
                std::memcpy(dst, src, static_cast<std::size_t>(copyW) * 4);
            }
            else
            {
                for (int col = 0; col < copyW; ++col)
                {
                    dst[col * 4 + 0] = src[col * 4 + 2];
                    dst[col * 4 + 1] = src[col * 4 + 1];
                    dst[col * 4 + 2] = src[col * 4 + 0];
                    dst[col * 4 + 3] = src[col * 4 + 3];
                }
            }
            if (copyW < w)
                std::memset(dst + static_cast<std::size_t>(copyW) * 4, 0,
                            static_cast<std::size_t>(w - copyW) * 4);
        }

        sysmem->UnlockRect();
    }

    // D9-64 fix: these were silent-throw stubs left over from D9-11's skeleton, never wired up by
    // D9-61/D9-82 (which only ever push depth/stencil state through the multi-field
    // ApplyDepthStencilState() path). GraphicsDevice::SetDepthTestEnabled()/SetDepthWriteEnabled()
    // are real public (CNAEXT) API that EasyGL honours -- a game (or, as found here, the reused
    // easygl_blendstate_opaque_test.cpp CTest) calling dev.SetDepthTestEnabled(false) on D3D9 threw
    // instead of taking effect. Unlike D3D11 (whose immutable ID3D11DepthStencilState must be
    // rebuilt whole from tracked fields), D3D9's render states are independently settable, so this
    // is a direct, single SetRenderState call -- no field-tracking struct needed.
    void DirectX9Renderer::SetDepthTestEnabled(bool enabled)
    {
        requestedDepthEnable_ = enabled;
        PushDepthStencilEnablesEXT("SetDepthTestEnabled");
    }

    // A target without a depth-stencil surface has no depth or stencil test to run: XNA draws into
    // a DepthFormat::None target as if both were off, and Direct3D 9 leaves a draw with
    // D3DRS_ZENABLE and no surface undefined. The requested values come back with the next target
    // that has a surface.
    void DirectX9Renderer::PushDepthStencilEnablesEXT(const char* context)
    {
        const bool hasDepth = HasDepthBuffer(activeDepthStencilFormatOrdinal_);
        const bool hasStencil = HasStencilBuffer(activeDepthStencilFormatOrdinal_);
        SetRenderStateCheckedEXT(D3DRS_ZENABLE,
                                 requestedDepthEnable_ && hasDepth ? D3DZB_TRUE : D3DZB_FALSE,
                                 kUnsafeDepthState, context);
        SetRenderStateCheckedEXT(D3DRS_ZWRITEENABLE,
                                 requestedDepthWriteEnable_ && hasDepth ? TRUE : FALSE,
                                 kUnsafeDepthState, context);
        SetRenderStateCheckedEXT(D3DRS_STENCILENABLE,
                                 requestedStencilEnable_ && hasStencil ? TRUE : FALSE,
                                 kUnsafeDepthState, context);
    }

    void DirectX9Renderer::SetDepthWriteEnabled(bool enabled)
    {
        requestedDepthWriteEnable_ = enabled;
        PushDepthStencilEnablesEXT("SetDepthWriteEnabled");
    }

    std::unique_ptr<IVertexBufferRenderer> DirectX9Renderer::CreateVertexBuffer(int vertex_capacity)
    {
        return std::make_unique<D3D9VertexBufferRenderer>(*this, device_.Get(), vertex_capacity);
    }

    std::unique_ptr<IIndexBufferRenderer> DirectX9Renderer::CreateIndexBuffer16(int index_capacity)
    {
        return std::make_unique<D3D9IndexBufferRenderer>(*this, device_.Get(), index_capacity, false);
    }

    std::unique_ptr<IIndexBufferRenderer> DirectX9Renderer::CreateIndexBuffer32(int index_capacity)
    {
        return std::make_unique<D3D9IndexBufferRenderer>(*this, device_.Get(), index_capacity, true);
    }

    IDirect3DVertexDeclaration9* DirectX9Renderer::GetOrCreateVertexDeclarationEXT(std::size_t strideInBytes)
    {
        auto it = vertexDeclCache_.find(strideInBytes);
        if (it != vertexDeclCache_.end()) return it->second.Get();

        UINT count = 0;
        const D3DVERTEXELEMENT9* elements = VertexElementsForStrideD3D9(strideInBytes, count);
        if (!elements || count == 0)
            throw std::runtime_error(
                "DirectX9Renderer: no vertex declaration for stride " + std::to_string(strideInBytes));

        ComPtr<IDirect3DVertexDeclaration9> decl;
        const HRESULT hr = device_->CreateVertexDeclaration(elements, decl.GetAddressOf());
        if (FAILED(hr))
            throw std::runtime_error("DirectX9Renderer: CreateVertexDeclaration failed, hr=" + FormatHr(hr));

        IDirect3DVertexDeclaration9* raw = decl.Get();
        vertexDeclCache_.emplace(strideInBytes, std::move(decl));
        return raw;
    }

    IDirect3DVertexDeclaration9* DirectX9Renderer::GetOrCreateVertexDeclarationEXT(
        const IVertexBufferRenderer& buffer, std::size_t strideInBytes)
    {
        const auto& d3dBuffer = static_cast<const D3D9VertexBufferRenderer&>(buffer);
        if (IDirect3DVertexDeclaration9* declaration = d3dBuffer.GetNativeVertexDeclarationEXT())
            return declaration;
        return GetOrCreateVertexDeclarationEXT(strideInBytes);
    }

    void DirectX9Renderer::DrawColoredPrimitives(const IVertexBufferRenderer& vb,
                                                     const Matrix& world, const Matrix& view, const Matrix& projection,
                                                     PrimitiveType primitive, int primitiveCount)
    {
        EnsureRenderReadyEXT();

        // D9-82: matches every other renderer's own DrawColoredPrimitives scope (BasicEffect with
        // VertexColorEnabled=true, DiffuseColor=white, fog disabled, no texture/lighting). Other
        // strides and full effect-aware dispatch are DrawPrimitivesEx's job, not yet implemented
        // (D9-82b/c) -- this row was split the same way D3D11's own DX-61 vs. DX-62..67 was.
        const auto& d3dVb = static_cast<const D3D9VertexBufferRenderer&>(vb);
        const std::size_t stride = d3dVb.GetStrideEXT() > 0 ? d3dVb.GetStrideEXT() : 16;
        if (stride != 16)
            throw std::runtime_error(
                "DirectX9Renderer::DrawColoredPrimitives: only stride-16 (VertexPositionColor) "
                "is implemented so far (DX9 D9-82)");

        if (!shaderCache_) shaderCache_ = std::make_unique<D3D9ShaderCache>(device_.Get());

        // fogEnabled=false, vertexColorEnabled=true, textureEnabled=false, lightingEnabled=false ->
        // ShaderIndex 3 -> "BasicEffect_VSBasicVcNoFog"/"BasicEffect_PSBasicNoFog" (D9-80's own
        // dispatch tables). Hardcoded to this one fixed variant (rather than a generic
        // name->register-table lookup) since this legacy path only ever needs this single shader
        // pair -- a generic lookup belongs to D9-82b/c's real effect-aware dispatch.
        const int shaderIndex = ComputeBasicEffectShaderIndex(
            /*fogEnabled=*/false, /*vertexColorEnabled=*/true, /*textureEnabled=*/false,
            /*lightingEnabled=*/false, /*preferPerPixelLighting=*/false, /*oneLight=*/false);
        IDirect3DVertexShader9* vs = shaderCache_->GetVertexShader(GetBasicEffectVertexShaderNameEXT(shaderIndex));
        IDirect3DPixelShader9* ps = shaderCache_->GetPixelShader(GetBasicEffectPixelShaderNameEXT(shaderIndex));
        device_->SetVertexShader(vs);
        device_->SetPixelShader(ps);

        // D9-72/D9-82: EffectParameter.SetValue(Matrix)'s real XNA upload convention -- register k
        // receives COLUMN k of the row-major World*View*Projection matrix (M1k,M2k,M3k,M4k), i.e.
        // the TRANSPOSE of Matrix::ToColumnMajor()'s own row-major-flat reading order. Verified
        // against FNA's EffectHelpers.SetWorldViewProjAndFog -> EffectParameter.SetValue(Matrix),
        // not assumed.
        const Matrix wvpT = Matrix::Transpose(world * view * projection);
        float wvpRegs[16];
        wvpT.ToColumnMajor(wvpRegs);
        UploadVertexShaderConstantEXT(device_.Get(), Shaders::kBasicEffect_VSBasicVcNoFog_Registers,
                                      static_cast<int>(std::size(Shaders::kBasicEffect_VSBasicVcNoFog_Registers)),
                                      "WorldViewProj", wvpRegs);
        const float diffuseWhite[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        UploadVertexShaderConstantEXT(device_.Get(), Shaders::kBasicEffect_VSBasicVcNoFog_Registers,
                                      static_cast<int>(std::size(Shaders::kBasicEffect_VSBasicVcNoFog_Registers)),
                                      "DiffuseColor", diffuseWhite);
        // BasicEffect_PSBasicNoFog has no named constants at all (D9-72's own register table is
        // empty for it) -- nothing to upload for the pixel stage.

        device_->SetVertexDeclaration(GetOrCreateVertexDeclarationEXT(vb, stride));
        device_->SetStreamSource(0, d3dVb.GetBufferEXT(), 0, static_cast<UINT>(stride));

        device_->DrawPrimitive(ToD3D9Topology(primitive), 0, static_cast<UINT>(primitiveCount));
    }

    void DirectX9Renderer::DrawIndexedColoredPrimitives(const IVertexBufferRenderer& vb, const IIndexBufferRenderer& ib,
                                                            const Matrix& world, const Matrix& view, const Matrix& projection,
                                                            PrimitiveType primitive, int primitiveCount)
    {
        EnsureRenderReadyEXT();

        // D9-82: indexed counterpart of DrawColoredPrimitives above -- same colored-only scope.
        const auto& d3dVb = static_cast<const D3D9VertexBufferRenderer&>(vb);
        const auto& d3dIb = static_cast<const D3D9IndexBufferRenderer&>(ib);
        const std::size_t stride = d3dVb.GetStrideEXT() > 0 ? d3dVb.GetStrideEXT() : 16;
        if (stride != 16)
            throw std::runtime_error(
                "DirectX9Renderer::DrawIndexedColoredPrimitives: only stride-16 "
                "(VertexPositionColor) is implemented so far (DX9 D9-82)");

        if (!shaderCache_) shaderCache_ = std::make_unique<D3D9ShaderCache>(device_.Get());

        const int shaderIndex = ComputeBasicEffectShaderIndex(
            /*fogEnabled=*/false, /*vertexColorEnabled=*/true, /*textureEnabled=*/false,
            /*lightingEnabled=*/false, /*preferPerPixelLighting=*/false, /*oneLight=*/false);
        IDirect3DVertexShader9* vs = shaderCache_->GetVertexShader(GetBasicEffectVertexShaderNameEXT(shaderIndex));
        IDirect3DPixelShader9* ps = shaderCache_->GetPixelShader(GetBasicEffectPixelShaderNameEXT(shaderIndex));
        device_->SetVertexShader(vs);
        device_->SetPixelShader(ps);

        const Matrix wvpT = Matrix::Transpose(world * view * projection);
        float wvpRegs[16];
        wvpT.ToColumnMajor(wvpRegs);
        UploadVertexShaderConstantEXT(device_.Get(), Shaders::kBasicEffect_VSBasicVcNoFog_Registers,
                                      static_cast<int>(std::size(Shaders::kBasicEffect_VSBasicVcNoFog_Registers)),
                                      "WorldViewProj", wvpRegs);
        const float diffuseWhite[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        UploadVertexShaderConstantEXT(device_.Get(), Shaders::kBasicEffect_VSBasicVcNoFog_Registers,
                                      static_cast<int>(std::size(Shaders::kBasicEffect_VSBasicVcNoFog_Registers)),
                                      "DiffuseColor", diffuseWhite);

        device_->SetVertexDeclaration(GetOrCreateVertexDeclarationEXT(vb, stride));
        device_->SetStreamSource(0, d3dVb.GetBufferEXT(), 0, static_cast<UINT>(stride));
        device_->SetIndices(d3dIb.GetBufferEXT());

        // NumVertices ("the number of vertices used, starting at BaseVertexIndex+MinVertexIndex" --
        // real D3D9 semantics, not "vertices to render") is safe to over-report as the full buffer's
        // own vertex count: IGraphicsRenderer::DrawIndexedColoredPrimitives() carries no separate
        // min-vertex-index/count from the caller to report a tighter range.
        device_->DrawIndexedPrimitive(ToD3D9Topology(primitive), 0, 0,
                                      static_cast<UINT>(d3dVb.GetVertexCount()),
                                      0, static_cast<UINT>(primitiveCount));
    }

    RendererFormatVerdict DirectX9Renderer::ClassifyRenderTargetFormatEXT(int surfaceFormat) const
    {
        if (surfaceFormat != 0 && (surfaceFormat < 13 || surfaceFormat > 19))
            return RendererFormatVerdict::Unsupported;
        return IsRenderTargetFormatSupportedByHardwareEXT(
            ResolveStorageFormatEXT(d3d9_.Get(), surfaceFormat, D3DUSAGE_RENDERTARGET,
                                    D3DRTYPE_TEXTURE).format,
            D3DRTYPE_TEXTURE, surfaceFormat == 19)
            ? RendererFormatVerdict::Supported : RendererFormatVerdict::Unsupported;
    }

    RendererFormatVerdict DirectX9Renderer::ClassifyRenderTargetCubeFormatEXT(int surfaceFormat) const
    {
        if (!(caps_.TextureCaps & D3DPTEXTURECAPS_CUBEMAP) ||
            (surfaceFormat != 0 && (surfaceFormat < 13 || surfaceFormat > 19)))
            return RendererFormatVerdict::Unsupported;
        return IsRenderTargetFormatSupportedByHardwareEXT(
            ResolveStorageFormatEXT(d3d9_.Get(), surfaceFormat, D3DUSAGE_RENDERTARGET,
                                    D3DRTYPE_CUBETEXTURE).format,
            D3DRTYPE_CUBETEXTURE, surfaceFormat == 19)
            ? RendererFormatVerdict::Supported : RendererFormatVerdict::Unsupported;
    }

    std::unique_ptr<IRenderTargetRenderer> DirectX9Renderer::CreateRenderTarget2DEXT(
        int w, int h, int depthFormat, bool preserveContents, bool mipMap,
        int multiSampleCount, int surfaceFormat)
    {
        (void)preserveContents;
        if (ClassifyRenderTargetFormatEXT(surfaceFormat) != RendererFormatVerdict::Supported)
            throw System::NotSupportedException("D3D9: unsupported render-target format");
        return std::make_unique<D3D9RenderTargetRenderer>(
            *this, device_.Get(), w, h, depthFormat, mipMap, multiSampleCount, surfaceFormat);
    }

    std::unique_ptr<IRenderTargetCubeRenderer> DirectX9Renderer::CreateRenderTargetCubeEXT(
        int size, int depthFormat, bool preserveContents, bool mipMap,
        int multiSampleCount, int surfaceFormat)
    {
        (void)preserveContents;
        (void)multiSampleCount;
        if (ClassifyRenderTargetCubeFormatEXT(surfaceFormat) != RendererFormatVerdict::Supported)
            throw System::NotSupportedException("D3D9: unsupported cube render-target format");
        return std::make_unique<D3D9RenderTargetCubeRenderer>(
            *this, device_.Get(), size, depthFormat, mipMap, surfaceFormat);
    }

    std::unique_ptr<ITextureRenderer> DirectX9Renderer::CreateTexture(const ImageData& data)
    {
        return std::make_unique<D3D9TextureRenderer>(device_.Get(), data);
    }

    RendererFormatVerdict DirectX9Renderer::ClassifySurfaceFormatEXT(int surfaceFormat) const
    {
        using Microsoft::Xna::Framework::Graphics::SurfaceFormat;
        const auto format = static_cast<SurfaceFormat>(surfaceFormat);
        // D3D9 has no format-level sRGB distinction: supporting these correctly also requires
        // binding D3DSAMP_SRGBTEXTURE per texture, which this renderer does not yet track.
        if (format == SurfaceFormat::ColorSrgbEXT ||
            format == SurfaceFormat::Dxt5SrgbEXT ||
            format == SurfaceFormat::Bc7EXT ||
            format == SurfaceFormat::Bc7SrgbEXT ||
            format == SurfaceFormat::ByteEXT ||
            format == SurfaceFormat::UShortEXT)
        {
            return RendererFormatVerdict::Unsupported;
        }

        const D3DFORMAT nativeFormat =
            ResolveStorageFormatEXT(d3d9_.Get(), surfaceFormat, 0, D3DRTYPE_TEXTURE).format;
        if (nativeFormat == D3DFMT_UNKNOWN)
            return RendererFormatVerdict::Unsupported;

        D3DDISPLAYMODE mode{};
        if (FAILED(d3d9_->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode)))
            return RendererFormatVerdict::Unsupported;
        const HRESULT result = d3d9_->CheckDeviceFormat(
            D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, mode.Format, 0, D3DRTYPE_TEXTURE, nativeFormat);
        return SUCCEEDED(result) ? RendererFormatVerdict::Supported
                                 : RendererFormatVerdict::Unsupported;
    }

    bool DirectX9Renderer::SupportsHalfFloatTextureLinearFilteringEXT() const
    {
        using Microsoft::Xna::Framework::Graphics::SurfaceFormat;
        if (ClassifySurfaceFormatEXT(static_cast<int>(SurfaceFormat::HalfVector4)) !=
            RendererFormatVerdict::Supported)
            return false;
        D3DDISPLAYMODE mode{};
        if (FAILED(d3d9_->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode)))
            return false;
        return SUCCEEDED(d3d9_->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, mode.Format,
                                                  D3DUSAGE_QUERY_FILTER, D3DRTYPE_TEXTURE,
                                                  D3DFMT_A16B16G16R16F));
    }

    RendererFormatVerdict DirectX9Renderer::ClassifyTextureCubeFormatEXT(int surfaceFormat) const
    {
        using Microsoft::Xna::Framework::Graphics::SurfaceFormat;
        if (!(caps_.TextureCaps & D3DPTEXTURECAPS_CUBEMAP))
            return RendererFormatVerdict::Unsupported;

        switch (static_cast<SurfaceFormat>(surfaceFormat))
        {
            case SurfaceFormat::Color:
            case SurfaceFormat::Bgr565:
            case SurfaceFormat::Bgra5551:
            case SurfaceFormat::Bgra4444:
            case SurfaceFormat::Dxt1:
            case SurfaceFormat::Dxt3:
            case SurfaceFormat::Dxt5:
            case SurfaceFormat::Rgba1010102:
            case SurfaceFormat::Rg32:
            case SurfaceFormat::Rgba64:
            case SurfaceFormat::Alpha8:
            case SurfaceFormat::Single:
            case SurfaceFormat::Vector2:
            case SurfaceFormat::Vector4:
            case SurfaceFormat::HalfSingle:
            case SurfaceFormat::HalfVector2:
            case SurfaceFormat::HalfVector4:
            case SurfaceFormat::HdrBlendable:
                break;
            default:
                return RendererFormatVerdict::Unsupported;
        }

        const D3DFORMAT nativeFormat =
            ResolveStorageFormatEXT(d3d9_.Get(), surfaceFormat, 0, D3DRTYPE_CUBETEXTURE).format;
        D3DDISPLAYMODE mode{};
        if (nativeFormat == D3DFMT_UNKNOWN ||
            FAILED(d3d9_->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode)))
        {
            return RendererFormatVerdict::Unsupported;
        }
        return SUCCEEDED(d3d9_->CheckDeviceFormat(
                   D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, mode.Format, 0,
                   D3DRTYPE_CUBETEXTURE, nativeFormat))
            ? RendererFormatVerdict::Supported
            : RendererFormatVerdict::Unsupported;
    }

    RendererFormatVerdict DirectX9Renderer::ClassifyTexture3DFormatEXT(int surfaceFormat) const
    {
        using Microsoft::Xna::Framework::Graphics::SurfaceFormat;
        if (caps_.MaxVolumeExtent == 0)
            return RendererFormatVerdict::Unsupported;

        switch (static_cast<SurfaceFormat>(surfaceFormat))
        {
            case SurfaceFormat::Color:
            case SurfaceFormat::Bgr565:
            case SurfaceFormat::Bgra5551:
            case SurfaceFormat::Bgra4444:
            case SurfaceFormat::Rgba1010102:
            case SurfaceFormat::Rg32:
            case SurfaceFormat::Rgba64:
            case SurfaceFormat::Alpha8:
            case SurfaceFormat::Single:
            case SurfaceFormat::Vector2:
            case SurfaceFormat::Vector4:
            case SurfaceFormat::HalfSingle:
            case SurfaceFormat::HalfVector2:
            case SurfaceFormat::HalfVector4:
            case SurfaceFormat::HdrBlendable:
                break;
            default:
                return RendererFormatVerdict::Unsupported;
        }

        const D3DFORMAT nativeFormat =
            ResolveStorageFormatEXT(d3d9_.Get(), surfaceFormat, 0, D3DRTYPE_VOLUMETEXTURE).format;
        D3DDISPLAYMODE mode{};
        if (nativeFormat == D3DFMT_UNKNOWN ||
            FAILED(d3d9_->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &mode)))
        {
            return RendererFormatVerdict::Unsupported;
        }
        return SUCCEEDED(d3d9_->CheckDeviceFormat(
                   D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, mode.Format, 0,
                   D3DRTYPE_VOLUMETEXTURE, nativeFormat))
            ? RendererFormatVerdict::Supported
            : RendererFormatVerdict::Unsupported;
    }

    bool DirectX9Renderer::IsCompressedCubeTransferFormatEXT(int surfaceFormat) const
    {
        using Microsoft::Xna::Framework::Graphics::SurfaceFormat;
        const auto format = static_cast<SurfaceFormat>(surfaceFormat);
        return (format == SurfaceFormat::Dxt1 || format == SurfaceFormat::Dxt3 ||
                format == SurfaceFormat::Dxt5) &&
               ClassifyTextureCubeFormatEXT(surfaceFormat) == RendererFormatVerdict::Supported;
    }

    std::unique_ptr<ITextureCubeRenderer> DirectX9Renderer::CreateTextureCube(int size, bool mipMap, int surfaceFormat)
    {
        if (!(caps_.TextureCaps & D3DPTEXTURECAPS_CUBEMAP)) return nullptr;
        return std::make_unique<D3D9TextureCubeRenderer>(device_.Get(), size, mipMap, surfaceFormat);
    }

    std::unique_ptr<ITexture3DRenderer> DirectX9Renderer::CreateTexture3D(int w, int h, int depth, bool mipMap, int surfaceFormat)
    {
        if (caps_.MaxVolumeExtent == 0) return nullptr;
        return std::make_unique<D3D9Texture3DRenderer>(device_.Get(), w, h, depth, mipMap, surfaceFormat);
    }

    std::unique_ptr<IRenderTargetRenderer> DirectX9Renderer::CreateRenderTarget2D(
        int w, int h, int depthFormat, bool /*preserveContents*/, bool mipMap, int multiSampleCount)
    {
        return std::make_unique<D3D9RenderTargetRenderer>(*this, device_.Get(), w, h, depthFormat,
                                                          mipMap, multiSampleCount);
    }

    std::unique_ptr<IRenderTargetCubeRenderer> DirectX9Renderer::CreateRenderTargetCube(
        int size, int depthFormat, bool preserveContents, bool mipMap, int /*multiSampleCount*/)
    {
        // Consumed by being deliberately unused. D3D9 has no load action at all --
        // SetRenderTarget swaps the surface and leaves its contents alone -- so a cube face is
        // preserved by construction, and the only clear it ever sees is the one
        // GraphicsDevice::SetRenderTargets issues for a DiscardContents target.
        (void) preserveContents;
        return std::make_unique<D3D9RenderTargetCubeRenderer>(*this, device_.Get(), size, depthFormat,
                                                              mipMap);
    }

    int DirectX9Renderer::ClampMultiSampleCountEXT(D3DFORMAT format, int requested) const
    {
        return NegotiateRenderTargetSamples(requested, [&](int candidate) {
            DWORD qualityLevels = 0;
            return SUCCEEDED(d3d9_->CheckDeviceMultiSampleType(
                D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, format, !isFullScreen_,
                static_cast<D3DMULTISAMPLE_TYPE>(candidate), &qualityLevels));
        });
    }

    void DirectX9Renderer::RestoreBackBufferRenderTargetEXT()
    {
        ComPtr<IDirect3DSurface9> backBuffer;
        const HRESULT hr = InvokeGetBackBufferEXT(backBuffer.GetAddressOf());
        if (FAILED(hr) || !backBuffer)
        {
            MarkStateUnsafeEXT(kUnsafeTargetBinding);
            ThrowScopedFailureEXT("IDirect3DDevice9::GetBackBuffer",
                                  FAILED(hr) ? hr : E_FAIL,
                                  "restoring the default render target");
        }

        IDirect3DSurface9* color = backBuffer.Get();
        BindRenderTargetSurfacesEXT(&color, 1, defaultDepthStencilSurface_.Get(),
                                    depthStencilFormatOrdinal_, width_, height_,
                                    "restoring the default render target");
    }

    void DirectX9Renderer::CacheDefaultDepthStencilSurfaceEXT()
    {
        defaultDepthStencilSurface_.Reset();
        if (!HasDepthBuffer(depthStencilFormatOrdinal_)) return;

        const HRESULT hr = InvokeGetDepthStencilSurfaceEXT(
            defaultDepthStencilSurface_.GetAddressOf());
        if (FAILED(hr) || !defaultDepthStencilSurface_)
        {
            ThrowScopedFailureEXT("IDirect3DDevice9::GetDepthStencilSurface",
                                  FAILED(hr) ? hr : E_FAIL,
                                  "caching the default depth-stencil surface");
        }
    }

    void DirectX9Renderer::CreateDepthStencilSurfaceEXT(
        UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE multiSample, DWORD quality,
        BOOL discard, IDirect3DSurface9** surface, const char* context)
    {
        if (surface) *surface = nullptr;
        const HRESULT hr = InvokeCreateDepthStencilSurfaceEXT(
            width, height, format, multiSample, quality, discard, surface);
        if (FAILED(hr) || !surface || !*surface)
        {
            if (surface) *surface = nullptr;
            ThrowScopedFailureEXT("IDirect3DDevice9::CreateDepthStencilSurface",
                                  FAILED(hr) ? hr : E_FAIL, context);
        }
    }

    void DirectX9Renderer::BindRenderTargetSurfacesEXT(
        IDirect3DSurface9* const* colorSurfaces, int colorCount,
        IDirect3DSurface9* depthStencilSurface, int depthStencilFormat,
        int width, int height, const char* context)
    {
        ThrowIfDeviceLost();
        const int targetSlots = std::max(1, static_cast<int>(caps_.NumSimultaneousRTs));
        if (!colorSurfaces || colorCount <= 0 || colorCount > targetSlots || !colorSurfaces[0])
            throw std::invalid_argument("D3D9 render-target transition has invalid color surfaces");

        struct BindingSnapshot
        {
            std::vector<ComPtr<IDirect3DSurface9>> colors;
            ComPtr<IDirect3DSurface9> depth;
            D3DVIEWPORT9 viewport{};
        } previous;
        previous.colors.resize(static_cast<std::size_t>(targetSlots));

        HRESULT failure = D3D_OK;
        const char* failedOperation = nullptr;
        for (int slot = 0; slot < targetSlots; ++slot)
        {
            HRESULT hr = InvokeGetRenderTargetEXT(
                static_cast<DWORD>(slot), previous.colors[static_cast<std::size_t>(slot)].GetAddressOf());
            if (hr == D3DERR_NOTFOUND)
            {
                previous.colors[static_cast<std::size_t>(slot)].Reset();
                continue;
            }
            if (FAILED(hr) || (slot == 0 && !previous.colors[0]))
            {
                failure = FAILED(hr) ? hr : E_FAIL;
                failedOperation = "IDirect3DDevice9::GetRenderTarget";
                break;
            }
        }
        if (SUCCEEDED(failure))
        {
            HRESULT hr = InvokeGetDepthStencilSurfaceEXT(previous.depth.GetAddressOf());
            if (hr == D3DERR_NOTFOUND)
            {
                previous.depth.Reset();
            }
            else if (FAILED(hr))
            {
                failure = hr;
                failedOperation = "IDirect3DDevice9::GetDepthStencilSurface";
            }
        }
        if (SUCCEEDED(failure))
        {
            const HRESULT hr = device_->GetViewport(&previous.viewport);
            if (FAILED(hr))
            {
                failure = hr;
                failedOperation = "IDirect3DDevice9::GetViewport";
            }
        }
        if (FAILED(failure))
        {
            MarkStateUnsafeEXT(kUnsafeTargetBinding);
            ThrowScopedFailureEXT(failedOperation, failure,
                                  std::string(context) + "; could not snapshot the previous binding");
        }

        auto rollback = [&]()
        {
            bool restored = true;
            // Mirror D3D9's normal binding order (color slots, then depth, then viewport).  The
            // pre-transition pair remains valid while the color slots are restored, exactly as it
            // did before this attempted switch.
            for (int slot = 0; slot < targetSlots; ++slot)
            {
                if (FAILED(InvokeSetRenderTargetEXT(
                        static_cast<DWORD>(slot), previous.colors[static_cast<std::size_t>(slot)].Get())))
                    restored = false;
            }
            if (FAILED(InvokeSetDepthStencilSurfaceEXT(previous.depth.Get()))) restored = false;
            if (FAILED(InvokeSetViewportEXT(previous.viewport))) restored = false;
            return restored;
        };

        for (int slot = 0; slot < targetSlots; ++slot)
        {
            IDirect3DSurface9* surface = slot < colorCount ? colorSurfaces[slot] : nullptr;
            failure = InvokeSetRenderTargetEXT(static_cast<DWORD>(slot), surface);
            if (FAILED(failure))
            {
                const bool restored = rollback();
                if (!restored) MarkStateUnsafeEXT(kUnsafeTargetBinding);
                ThrowScopedFailureEXT("IDirect3DDevice9::SetRenderTarget", failure,
                                      std::string(context) + (restored
                                          ? "; previous target/depth/viewport restored"
                                          : "; rollback failed; target binding is unsafe"));
            }
        }

        failure = InvokeSetDepthStencilSurfaceEXT(depthStencilSurface);
        if (FAILED(failure))
        {
            const bool restored = rollback();
            if (!restored) MarkStateUnsafeEXT(kUnsafeTargetBinding);
            ThrowScopedFailureEXT("IDirect3DDevice9::SetDepthStencilSurface", failure,
                                  std::string(context) + (restored
                                      ? "; previous target/depth/viewport restored"
                                      : "; rollback failed; target binding is unsafe"));
        }

        D3DVIEWPORT9 viewport{};
        viewport.X = 0;
        viewport.Y = 0;
        viewport.Width = static_cast<DWORD>(width);
        viewport.Height = static_cast<DWORD>(height);
        viewport.MinZ = 0.0f;
        viewport.MaxZ = 1.0f;
        failure = InvokeSetViewportEXT(viewport);
        if (FAILED(failure))
        {
            const bool restored = rollback();
            if (!restored) MarkStateUnsafeEXT(kUnsafeTargetBinding);
            ThrowScopedFailureEXT("IDirect3DDevice9::SetViewport", failure,
                                  std::string(context) + (restored
                                      ? "; previous target/depth/viewport restored"
                                      : "; rollback failed; target binding is unsafe"));
        }

        MarkStateKnownEXT(kUnsafeTargetBinding);
        const bool depthChanged =
            HasDepthBuffer(activeDepthStencilFormatOrdinal_) != HasDepthBuffer(depthStencilFormat) ||
            HasStencilBuffer(activeDepthStencilFormatOrdinal_) != HasStencilBuffer(depthStencilFormat);
        activeDepthStencilFormatOrdinal_ = depthStencilFormat;
        if (depthChanged) PushDepthStencilEnablesEXT(context);
    }

    void DirectX9Renderer::ResolveBoundTargetsEXT()
    {
        if (currentCustomRT_) currentCustomRT_->ResolveForTransitionEXT();
        if (currentCustomCubeRT_) currentCustomCubeRT_->ResolveForTransitionEXT();
        for (D3D9RenderTargetRenderer* target : mrtTargets_) target->ResolveForTransitionEXT();
        for (D3D9RenderTargetCubeRenderer* cube : mrtCubes_) cube->ResolveForTransitionEXT();
    }

    void DirectX9Renderer::SetRenderTarget2D(IRenderTargetRenderer* rt)
    {
        if (!rt)
        {
            // Resolve before the checked transition, but do NOT restore first: the transaction
            // snapshots the currently-bound pair so a failed back-buffer restore can put this pair
            // back exactly instead of silently leaving an ambiguous half-switch.
            ResolveBoundTargetsEXT();
            RestoreBackBufferRenderTargetEXT();
            currentCustomRT_ = nullptr;
            currentCustomCubeRT_ = nullptr;
            mrtTargets_.clear();
            mrtCubes_.clear();
            return;
        }
        auto* d3d9Rt = static_cast<D3D9RenderTargetRenderer*>(rt);
        if (currentCustomRT_ && currentCustomRT_ != d3d9Rt)
            currentCustomRT_->ResolveForTransitionEXT();
        if (currentCustomCubeRT_) currentCustomCubeRT_->ResolveForTransitionEXT();
        for (D3D9RenderTargetRenderer* target : mrtTargets_) target->ResolveForTransitionEXT();
        for (D3D9RenderTargetCubeRenderer* cube : mrtCubes_) cube->ResolveForTransitionEXT();
        d3d9Rt->BindAsRenderTarget();
        // Commit renderer bookkeeping only after the entire color/depth/viewport transition
        // succeeds.  A throwing bind therefore leaves the previous native binding and pointer
        // authoritative for retry A -> failure(B) -> A/B.
        currentCustomRT_ = d3d9Rt;
        currentCustomCubeRT_ = nullptr;
        mrtTargets_.clear();
        mrtCubes_.clear();
    }

    void DirectX9Renderer::SetRenderTargetCubeFace(IRenderTargetCubeRenderer* rt, int face)
    {
        if (!rt)
        {
            ResolveBoundTargetsEXT();
            RestoreBackBufferRenderTargetEXT();
            currentCustomRT_ = nullptr;
            currentCustomCubeRT_ = nullptr;
            mrtTargets_.clear();
            mrtCubes_.clear();
            return;
        }
        auto* d3d9CubeRt = static_cast<D3D9RenderTargetCubeRenderer*>(rt);
        if (currentCustomRT_) currentCustomRT_->ResolveForTransitionEXT();
        if (currentCustomCubeRT_ && currentCustomCubeRT_ != d3d9CubeRt)
            currentCustomCubeRT_->ResolveForTransitionEXT();
        for (D3D9RenderTargetRenderer* target : mrtTargets_) target->ResolveForTransitionEXT();
        for (D3D9RenderTargetCubeRenderer* cube : mrtCubes_)
            if (cube != d3d9CubeRt) cube->ResolveForTransitionEXT();
        d3d9CubeRt->BindAsRenderTargetFace(face);
        currentCustomCubeRT_ = d3d9CubeRt;
        currentCustomRT_ = nullptr;
        mrtTargets_.clear();
        mrtCubes_.clear();
    }

    void DirectX9Renderer::SetRenderTargets(
        const RenderTargetBindingDescriptor* renderTargets, int count)
    {
        if (!renderTargets || count <= 0)
        {
            SetRenderTarget2D(nullptr);
            return;
        }
        // GraphicsDevice normalizes both singular public overloads through SetRenderTargets().
        // Keep one target on the tracked path so its resolve runs before the next transition.
        if (count == 1)
        {
            if (renderTargets[0].IsRenderTargetCubeFace())
                SetRenderTargetCubeFace(
                    renderTargets[0].GetRenderTargetCube(),
                    renderTargets[0].GetCubeFace());
            else
                SetRenderTarget2D(renderTargets[0].GetRenderTarget2D());
            return;
        }
        // design decision 13: over-request throws rather than silently degrading (see this
        // method's own header comment) -- NumSimultaneousRTs is a genuine D3DCAPS9 hardware limit
        // (commonly 4), not an arbitrary array-size cap.
        if (count > static_cast<int>(caps_.NumSimultaneousRTs))
        {
            throw std::runtime_error(
                "DirectX9Renderer::SetRenderTargets: requested " + std::to_string(count) +
                " render targets, this device only supports " +
                std::to_string(caps_.NumSimultaneousRTs) + " (D3DCAPS9::NumSimultaneousRTs)");
        }

        // Finish what is bound now -- single target or a previous set -- before any member of the
        // new set changes its rendered face.
        ResolveBoundTargetsEXT();

        // E01: a RenderTargetCube face may sit in any slot, as in XNA (SetRenderTarget(i, ...) of
        // IDirect3DCubeTexture9::GetCubeMapSurface is ordinary Direct3D 9). The face surfaces are
        // held until the bind below has taken its own references.
        std::vector<IDirect3DSurface9*> colorSurfaces;
        std::vector<ComPtr<IDirect3DSurface9>> faceSurfaces;
        std::vector<D3D9RenderTargetRenderer*> targets;
        std::vector<D3D9RenderTargetCubeRenderer*> cubes;
        colorSurfaces.reserve(static_cast<std::size_t>(count));
        faceSurfaces.reserve(static_cast<std::size_t>(count));
        for (int i = 0; i < count; ++i)
        {
            if (renderTargets[i].IsRenderTargetCubeFace())
            {
                auto* cube = static_cast<D3D9RenderTargetCubeRenderer*>(
                    renderTargets[i].GetRenderTargetCube());
                faceSurfaces.push_back(
                    cube->PrepareFaceSurfaceEXT(static_cast<int>(renderTargets[i].GetCubeFace())));
                colorSurfaces.push_back(faceSurfaces.back().Get());
                cubes.push_back(cube);
            }
            else
            {
                auto* d3d9Rt = static_cast<D3D9RenderTargetRenderer*>(
                    renderTargets[i].GetRenderTarget2D());
                d3d9Rt->EnsureReadyEXT();
                colorSurfaces.push_back(d3d9Rt->GetActiveColorSurfaceEXT());
                targets.push_back(d3d9Rt);
            }
        }

        // Slot 0 supplies the depth-stencil surface and the extent, as for a single target.
        if (renderTargets[0].IsRenderTargetCubeFace())
        {
            auto* first = static_cast<D3D9RenderTargetCubeRenderer*>(
                renderTargets[0].GetRenderTargetCube());
            BindRenderTargetSurfacesEXT(colorSurfaces.data(), count,
                                        first->GetDepthStencilSurfaceEXT(),
                                        first->GetDepthStencilFormatEXT(), first->GetSize(),
                                        first->GetSize(), "binding multiple render targets");
        }
        else
        {
            auto* first = static_cast<D3D9RenderTargetRenderer*>(
                renderTargets[0].GetRenderTarget2D());
            BindRenderTargetSurfacesEXT(colorSurfaces.data(), count,
                                        first->GetDepthStencilSurfaceEXT(),
                                        first->GetDepthStencilFormatEXT(), first->GetWidth(),
                                        first->GetHeight(), "binding multiple render targets");
        }
        currentCustomRT_ = nullptr;
        currentCustomCubeRT_ = nullptr;
        // A set is tracked as its members: the next transition (a single target, another set, or
        // the back buffer) resolves each of them.
        mrtTargets_ = std::move(targets);
        mrtCubes_ = std::move(cubes);
    }

    std::unique_ptr<IOcclusionQueryRenderer> DirectX9Renderer::CreateOcclusionQuery()
    {
        // Official D3D9 support-probe idiom: CreateQuery(type, nullptr) succeeds iff the device
        // supports the query type, without actually creating one.
        if (FAILED(device_->CreateQuery(D3DQUERYTYPE_OCCLUSION, nullptr))) return nullptr;
        return std::make_unique<D3D9OcclusionQueryRenderer>(device_.Get());
    }

    std::unique_ptr<ISpriteBatchRenderer> DirectX9Renderer::CreateSpriteBatch()
    {
        return std::make_unique<D3D9SpriteBatchRenderer>(this);
    }

    std::unique_ptr<IEffectRenderer> DirectX9Renderer::CreateEffectRenderer(
        const std::string& vertSrc, const std::string& fragSrc)
    {
        using Microsoft::Xna::Framework::Graphics::GraphicsProfile;
        const bool hiDef = static_cast<GraphicsProfile>(graphicsProfileOrdinal_) == GraphicsProfile::HiDef;
        auto renderer = std::make_unique<D3D9EffectRenderer>(device_.Get(), hiDef);
        if (!vertSrc.empty() && !fragSrc.empty())
            renderer->CompileProgram(vertSrc, fragSrc);
        return renderer;
    }

    ShaderDialectEXT DirectX9Renderer::GetShaderDialectEXT() const
    {
        return ShaderDialectEXT::Hlsl;
    }

    bool DirectX9Renderer::SupportsShaderLanguageEXT(const int language, const int stage) const
    {
        if (language != static_cast<int>(CNA::ShaderLanguageEXT::Hlsl)) return false;
        const auto shaderStage = static_cast<CNA::ShaderStageEXT>(stage);
        return shaderStage == CNA::ShaderStageEXT::Vertex
            || shaderStage == CNA::ShaderStageEXT::Fragment;
    }

    bool DirectX9Renderer::ExecutesShaderEffectSourceEXT() const
    {
        return true;
    }

    void DirectX9Renderer::SetSwapInterval(int interval)
    {
        // Unlike D3D11 (DXGI's Present() takes a sync-interval argument directly, applied
        // ad hoc per frame), D3D9 has no such per-Present() knob -- PresentationInterval only
        // exists as a D3DPRESENT_PARAMETERS field, settable solely through CreateDevice/Reset().
        // So this must go through the same presentationDirty_/EnsureDeviceSize() reset path as
        // UpdatePresentationFormatEXT() above, including its D9-64 "apply immediately, don't defer
        // to the next Present()" reasoning: a game may Clear()/draw before ever presenting.
        if (interval == swapInterval_) return;
        swapInterval_ = interval;
        presentationDirty_ = true;
        EnsureDeviceSize();
    }

    void DirectX9Renderer::ApplyBlendState(int colorSrcBlend, int alphaSrcBlend,
                                               int colorDstBlend, int alphaDstBlend,
                                               int colorBlendFunc, int alphaBlendFunc,
                                               const BlendWriteState& writeState)
    {
        SetRenderStateCheckedEXT(D3DRS_ALPHABLENDENABLE, TRUE, kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_ALPHABLENDENABLE)");
        SetRenderStateCheckedEXT(D3DRS_SEPARATEALPHABLENDENABLE, TRUE, kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_SEPARATEALPHABLENDENABLE)");
        SetRenderStateCheckedEXT(D3DRS_SRCBLEND, BlendToD3D9(colorSrcBlend), kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_SRCBLEND)");
        SetRenderStateCheckedEXT(D3DRS_DESTBLEND, BlendToD3D9(colorDstBlend), kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_DESTBLEND)");
        SetRenderStateCheckedEXT(D3DRS_BLENDOP, BlendFunctionToD3D9(colorBlendFunc), kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_BLENDOP)");
        SetRenderStateCheckedEXT(D3DRS_SRCBLENDALPHA, BlendToD3D9(alphaSrcBlend), kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_SRCBLENDALPHA)");
        SetRenderStateCheckedEXT(D3DRS_DESTBLENDALPHA, BlendToD3D9(alphaDstBlend), kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_DESTBLENDALPHA)");
        SetRenderStateCheckedEXT(D3DRS_BLENDOPALPHA, BlendFunctionToD3D9(alphaBlendFunc), kUnsafeBlendState,
                                 "ApplyBlendState(D3DRS_BLENDOPALPHA)");
        // XNA ColorWriteChannels (R=1,G=2,B=4,A=8) is bit-identical to
        // D3DCOLORWRITEENABLE_*, so the raw value drops straight into D3DRS_COLORWRITEENABLE. These
        // are dynamic render states (no state object → nothing to cache/key). Slot 0 is always
        // supported; the independent per-RT masks (slots 1/2/3) need D3DPMISCCAPS_INDEPENDENTWRITEMASKS.
        SetRenderStateCheckedEXT(D3DRS_COLORWRITEENABLE,
                                 static_cast<DWORD>(writeState.colorWriteChannels[0] & 0xF),
                                 kUnsafeBlendState, "ApplyBlendState(D3DRS_COLORWRITEENABLE)");
        if (caps_.PrimitiveMiscCaps & D3DPMISCCAPS_INDEPENDENTWRITEMASKS)
        {
            SetRenderStateCheckedEXT(D3DRS_COLORWRITEENABLE1,
                                     static_cast<DWORD>(writeState.colorWriteChannels[1] & 0xF),
                                     kUnsafeBlendState, "ApplyBlendState(D3DRS_COLORWRITEENABLE1)");
            SetRenderStateCheckedEXT(D3DRS_COLORWRITEENABLE2,
                                     static_cast<DWORD>(writeState.colorWriteChannels[2] & 0xF),
                                     kUnsafeBlendState, "ApplyBlendState(D3DRS_COLORWRITEENABLE2)");
            SetRenderStateCheckedEXT(D3DRS_COLORWRITEENABLE3,
                                     static_cast<DWORD>(writeState.colorWriteChannels[3] & 0xF),
                                     kUnsafeBlendState, "ApplyBlendState(D3DRS_COLORWRITEENABLE3)");
        }
        // BlendState.MultiSampleMask → D3DRS_MULTISAMPLEMASK (dynamic; only affects MSAA targets).
        SetRenderStateCheckedEXT(D3DRS_MULTISAMPLEMASK, static_cast<DWORD>(writeState.multiSampleMask),
                                 kUnsafeBlendState, "ApplyBlendState(D3DRS_MULTISAMPLEMASK)");
        MarkStateKnownEXT(kUnsafeBlendState);
    }

    void DirectX9Renderer::SetBlendFactor(float r, float g, float b, float a)
    {
        SetRenderStateCheckedEXT(D3DRS_BLENDFACTOR, SaturatedColorValue(r, g, b, a),
                                 kUnsafeBlendState, "SetBlendFactor(D3DRS_BLENDFACTOR)");
    }

    void DirectX9Renderer::ApplyDepthStencilState(bool depthEnable, bool depthWriteEnable,
                                                      int depthFunc,
                                                      bool stencilEnable, int stencilFunc,
                                                      int stencilPass, int stencilFail, int stencilDepthFail,
                                                      int stencilMask, int stencilWriteMask, int referenceStencil,
                                                      bool twoSidedStencilMode,
                                                      int ccwStencilFunc, int ccwStencilPass,
                                                      int ccwStencilFail, int ccwStencilDepthFail)
    {
        requestedDepthEnable_ = depthEnable;
        requestedDepthWriteEnable_ = depthWriteEnable;
        requestedStencilEnable_ = stencilEnable;
        PushDepthStencilEnablesEXT("ApplyDepthStencilState");
        SetRenderStateCheckedEXT(D3DRS_ZFUNC, CompareFunctionToD3D9(depthFunc), kUnsafeDepthState,
                                 "ApplyDepthStencilState(D3DRS_ZFUNC)");
        SetRenderStateCheckedEXT(D3DRS_STENCILFUNC, CompareFunctionToD3D9(stencilFunc), kUnsafeDepthState,
                                 "ApplyDepthStencilState(D3DRS_STENCILFUNC)");
        SetRenderStateCheckedEXT(D3DRS_STENCILPASS, StencilOperationToD3D9(stencilPass), kUnsafeDepthState,
                                 "ApplyDepthStencilState(D3DRS_STENCILPASS)");
        SetRenderStateCheckedEXT(D3DRS_STENCILFAIL, StencilOperationToD3D9(stencilFail), kUnsafeDepthState,
                                 "ApplyDepthStencilState(D3DRS_STENCILFAIL)");
        SetRenderStateCheckedEXT(D3DRS_STENCILZFAIL, StencilOperationToD3D9(stencilDepthFail), kUnsafeDepthState,
                                 "ApplyDepthStencilState(D3DRS_STENCILZFAIL)");
        SetRenderStateCheckedEXT(D3DRS_STENCILMASK, static_cast<DWORD>(stencilMask), kUnsafeDepthState,
                                 "ApplyDepthStencilState(D3DRS_STENCILMASK)");
        SetRenderStateCheckedEXT(D3DRS_STENCILWRITEMASK, static_cast<DWORD>(stencilWriteMask),
                                 kUnsafeDepthState, "ApplyDepthStencilState(D3DRS_STENCILWRITEMASK)");
        SetRenderStateCheckedEXT(D3DRS_STENCILREF, static_cast<DWORD>(referenceStencil), kUnsafeDepthState,
                                 "ApplyDepthStencilState(D3DRS_STENCILREF)");
        SetRenderStateCheckedEXT(D3DRS_TWOSIDEDSTENCILMODE, twoSidedStencilMode ? TRUE : FALSE,
                                 kUnsafeDepthState, "ApplyDepthStencilState(D3DRS_TWOSIDEDSTENCILMODE)");
        SetRenderStateCheckedEXT(D3DRS_CCW_STENCILFUNC, CompareFunctionToD3D9(ccwStencilFunc),
                                 kUnsafeDepthState, "ApplyDepthStencilState(D3DRS_CCW_STENCILFUNC)");
        SetRenderStateCheckedEXT(D3DRS_CCW_STENCILPASS, StencilOperationToD3D9(ccwStencilPass),
                                 kUnsafeDepthState, "ApplyDepthStencilState(D3DRS_CCW_STENCILPASS)");
        SetRenderStateCheckedEXT(D3DRS_CCW_STENCILFAIL, StencilOperationToD3D9(ccwStencilFail),
                                 kUnsafeDepthState, "ApplyDepthStencilState(D3DRS_CCW_STENCILFAIL)");
        SetRenderStateCheckedEXT(D3DRS_CCW_STENCILZFAIL, StencilOperationToD3D9(ccwStencilDepthFail),
                                 kUnsafeDepthState, "ApplyDepthStencilState(D3DRS_CCW_STENCILZFAIL)");
        MarkStateKnownEXT(kUnsafeDepthState);
    }

    void DirectX9Renderer::SetReferenceStencil(int value)
    {
        SetRenderStateCheckedEXT(D3DRS_STENCILREF, static_cast<DWORD>(value), kUnsafeDepthState,
                                 "SetReferenceStencil(D3DRS_STENCILREF)");
    }

    void DirectX9Renderer::ApplyRasterizerState(int cullMode, int fillMode,
                                                    bool scissorTestEnable,
                                                    float depthBias, float slopeScaleDepthBias)
    {
        SetRenderStateCheckedEXT(D3DRS_CULLMODE, CullModeToD3D9(cullMode), kUnsafeRasterizerState,
                                 "ApplyRasterizerState(D3DRS_CULLMODE)");
        SetRenderStateCheckedEXT(D3DRS_FILLMODE, FillModeToD3D9(fillMode), kUnsafeRasterizerState,
                                 "ApplyRasterizerState(D3DRS_FILLMODE)");
        SetRenderStateCheckedEXT(D3DRS_SCISSORTESTENABLE, scissorTestEnable ? TRUE : FALSE,
                                 kUnsafeRasterizerState,
                                 "ApplyRasterizerState(D3DRS_SCISSORTESTENABLE)");
        // D3D9's D3DRS_DEPTHBIAS/SLOPESCALEDEPTHBIAS are floats (unlike D3D11's INT DepthBias) --
        // XNA's own float DepthBias/SlopeScaleDepthBias (Task 767's "r"-scaled convention) map
        // through directly, with no unit conversion needed (D3D11 needed to round to an INT; D3D9
        // needs no such step since both are already float) -- SetRenderState() still takes a DWORD
        // parameter for these, so the float bits are reinterpreted, not numerically converted.
        SetRenderStateCheckedEXT(D3DRS_DEPTHBIAS, std::bit_cast<DWORD>(depthBias),
                                 kUnsafeRasterizerState, "ApplyRasterizerState(D3DRS_DEPTHBIAS)");
        SetRenderStateCheckedEXT(D3DRS_SLOPESCALEDEPTHBIAS, std::bit_cast<DWORD>(slopeScaleDepthBias),
                                 kUnsafeRasterizerState,
                                 "ApplyRasterizerState(D3DRS_SLOPESCALEDEPTHBIAS)");
        MarkStateKnownEXT(kUnsafeRasterizerState);
    }

    void DirectX9Renderer::ApplyRasterizerMultiSampleState(bool enabled)
    {
        // Microsoft XNA writes this render state (161) for RasterizerState.MultiSampleAntiAlias;
        // the renderer seam's no-op left the device default TRUE in place (CNA-FIX-L20).
        SetRenderStateCheckedEXT(D3DRS_MULTISAMPLEANTIALIAS, enabled ? TRUE : FALSE,
                                 kUnsafeRasterizerState,
                                 "ApplyRasterizerMultiSampleState(D3DRS_MULTISAMPLEANTIALIAS)");
    }

    void DirectX9Renderer::SetScissorRect(int x, int y, int w, int h)
    {
        RECT rect{};
        rect.left = x;
        rect.top = y;
        rect.right = x + w;
        rect.bottom = y + h;
        SetScissorRectCheckedEXT(rect, kUnsafeScissor, "SetScissorRect");
        MarkStateKnownEXT(kUnsafeScissor);
    }

    void DirectX9Renderer::ApplySamplerState(int slot, int filter, int addressU, int addressV, int maxAnisotropy)
    {
        if (slot < 0 || slot >= static_cast<int>(caps_.MaxSimultaneousTextures)) return;

        const DWORD sampler = static_cast<DWORD>(slot);
        const D3D9FilterTriple filterTriple = TextureFilterToD3D9(filter);
        device_->SetSamplerState(sampler, D3DSAMP_MINFILTER, static_cast<DWORD>(filterTriple.min));
        device_->SetSamplerState(sampler, D3DSAMP_MAGFILTER, static_cast<DWORD>(filterTriple.mag));
        device_->SetSamplerState(sampler, D3DSAMP_MIPFILTER, static_cast<DWORD>(filterTriple.mip));
        device_->SetSamplerState(sampler, D3DSAMP_ADDRESSU, static_cast<DWORD>(TextureAddressModeToD3D9(addressU)));
        device_->SetSamplerState(sampler, D3DSAMP_ADDRESSV, static_cast<DWORD>(TextureAddressModeToD3D9(addressV)));
        device_->SetSamplerState(sampler, D3DSAMP_MAXANISOTROPY, static_cast<DWORD>(maxAnisotropy));
        device_->SetSamplerState(sampler, D3DSAMP_ADDRESSW, static_cast<DWORD>(TextureAddressModeToD3D9(addressV)));
        device_->SetSamplerState(sampler, D3DSAMP_MAXMIPLEVEL, 0);
        device_->SetSamplerState(sampler, D3DSAMP_MIPMAPLODBIAS, std::bit_cast<DWORD>(0.0f));
    }

    void DirectX9Renderer::ApplySamplerMipState(int slot, int maxMipLevel, float lodBias)
    {
        if (slot < 0 || slot >= static_cast<int>(caps_.MaxSimultaneousTextures)) return;
        const DWORD sampler = static_cast<DWORD>(slot);
        // XNA writes MaxMipLevel as an unsigned DWORD, so a negative value becomes a huge one
        // that Direct3D clamps to the last level; clamping it to 0 instead would select the base.
        device_->SetSamplerState(sampler, D3DSAMP_MAXMIPLEVEL,
                                 static_cast<DWORD>(static_cast<unsigned int>(maxMipLevel)));
        device_->SetSamplerState(sampler, D3DSAMP_MIPMAPLODBIAS, std::bit_cast<DWORD>(lodBias));
    }

    void DirectX9Renderer::ApplySamplerAddressW(int slot, int addressW)
    {
        if (slot < 0 || slot >= static_cast<int>(caps_.MaxSimultaneousTextures)) return;
        device_->SetSamplerState(static_cast<DWORD>(slot), D3DSAMP_ADDRESSW,
                                 static_cast<DWORD>(TextureAddressModeToD3D9(addressW)));
    }

    void DirectX9Renderer::SetViewport(int x, int y, int w, int h, float minDepth, float maxDepth)
    {
        ThrowIfDeviceLost();
        ComPtr<IDirect3DSurface9> target;
        HRESULT hr = InvokeGetRenderTargetEXT(0, target.GetAddressOf());
        if (FAILED(hr)) ThrowScopedFailureEXT("IDirect3DDevice9::GetRenderTarget", hr, "SetViewport");
        D3DSURFACE_DESC desc{};
        hr = target->GetDesc(&desc);
        if (FAILED(hr)) ThrowScopedFailureEXT("IDirect3DSurface9::GetDesc", hr, "SetViewport");
        // D3D9 rejects out-of-target viewports. Retain the requested rectangle so the sprite
        // projection can preserve Overscan coordinates after clipping the native rectangle.
        const int left = std::clamp(x, 0, static_cast<int>(desc.Width));
        const int top = std::clamp(y, 0, static_cast<int>(desc.Height));
        const int right = static_cast<int>(std::clamp<std::int64_t>(
            static_cast<std::int64_t>(x) + w, left, desc.Width));
        const int bottom = static_cast<int>(std::clamp<std::int64_t>(
            static_cast<std::int64_t>(y) + h, top, desc.Height));
        D3DVIEWPORT9 vp{};
        vp.X = static_cast<DWORD>(left);
        vp.Y = static_cast<DWORD>(top);
        vp.Width = static_cast<DWORD>(right - left);
        vp.Height = static_cast<DWORD>(bottom - top);
        vp.MinZ = minDepth;
        vp.MaxZ = maxDepth;
        SetViewportCheckedEXT(vp, kUnsafeViewport, "SetViewport");
        spriteViewport_ = Rectangle(x, y, w, h);
        MarkStateKnownEXT(kUnsafeViewport);
    }

    void DirectX9Renderer::SetContextRecoveryEnabled(bool)
    {
        // Nothing to switch off: D3D9 textures live in D3DPOOL_MANAGED, which the runtime itself
        // restores after a Reset, so this renderer keeps no recovery registry or CPU shadow of its
        // own. The framework-level shadow (Texture2D) is GraphicsDevice's to free.
    }

    void DirectX9Renderer::SetStringMarkerEXT(const char* marker)
    {
        // A label for graphics debuggers (PIX, RenderDoc): Direct3D 9's own D3DPERF_SetMarker. It needs no live frame and
        // does nothing when no debugger is attached, so it is safe to call from anywhere. It used to throw "not yet
        // implemented", which turned a debugging aid into a crash in the museum's point-cloud room.
        if (marker == nullptr) return;
        const int length = MultiByteToWideChar(CP_UTF8, 0, marker, -1, nullptr, 0);
        if (length <= 0) return;
        std::wstring wide(static_cast<std::size_t>(length), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, marker, -1, wide.data(), length);
        D3DPERF_SetMarker(D3DCOLOR_XRGB(255, 255, 255), wide.c_str());
    }

    void DirectX9Renderer::DebugSimulateContextLoss()
    {
        // D9-34: this is the pre-existing, GraphicsDevice-calls-into-renderer test channel (design
        // decision: reuse it rather than invent a new one) -- genuinely sets deviceLost_ and fires
        // the real DeviceLost event, even though nothing actually lost the D3D9 device. Lets the
        // full Lost->Resetting->Reset event sequence and a real Reset() call be exercised
        // deterministically, since DXVK will rarely lose the device naturally (design decision 2's
        // own documented cost).
        if (deviceLost_) return;
        deviceLost_ = true;
        simulatedDeviceLoss_ = true;
        if (deviceEventCallback_) deviceEventCallback_(RendererDeviceEvent::Lost);
    }

    void DirectX9Renderer::DebugRestoreContext()
    {
        // D9-34: the simulated counterpart of PollDeviceLost() -- skips the real
        // TestCooperativeLevel() wait (nothing genuinely lost the device, so it would never report
        // D3DERR_DEVICENOTRESET) and goes straight to the real Resetting->Reset()->Reset sequence.
        if (!deviceLost_) return;
        PerformResetRecovery();
    }

    // --- GraphicsProfile ceilings (docs/runtime-renderer-selection.md design decision 9) -----------------
    //
    // D9-100's own table, previously enforced from #ifdef CNA_RENDERER_DIRECTX9 blocks inside
    // Texture2D/Texture3D/TextureCube/GraphicsDevice. Checked as profile CEILINGS, not hardware
    // queries: even where this device could allocate more, a Reach-profile game is restricted to
    // the profile's limit, which is what XNA's portability guarantee means.

    int DirectX9Renderer::GetMaxTextureSizeForProfileEXT(int graphicsProfile) const
    {
        return MaxTextureSizeForProfileEXT(graphicsProfile);
    }

    int DirectX9Renderer::GetMaxRenderTargetsForProfileEXT(int graphicsProfile) const
    {
        return MaxRenderTargetsForProfileEXT(graphicsProfile);
    }

    int DirectX9Renderer::GetMaxCubeSizeForProfileEXT(int graphicsProfile) const
    {
        return MaxCubeSizeForProfileEXT(graphicsProfile);
    }

    int DirectX9Renderer::GetMaxVolumeExtentForProfileEXT(int graphicsProfile) const
    {
        return MaxVolumeExtentForProfileEXT(graphicsProfile);
    }
}

namespace CNA::Internal::Renderers
{
    // docs/runtime-renderer-selection.md design decision 4: declared in this family's own
    // namespace so several renderer archives can link into one binary, then defined
    // below with a qualified name -- the body keeps its place unchanged.
    namespace DirectX9 { std::unique_ptr<IGraphicsRenderer> CreateGraphicsRenderer(const GraphicsRendererCreateArgs& args); }

    std::unique_ptr<IGraphicsRenderer> DirectX9::CreateGraphicsRenderer(const GraphicsRendererCreateArgs& args)
    {
        return std::make_unique<DirectX9::DirectX9Renderer>(args);
    }
}
