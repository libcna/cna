// SPDX-License-Identifier: MS-PL
#pragma once

// DX9 Phase D9-3 (D9-30/D9-31): real Direct3DCreate9/CreateDevice + Clear/Present/
// ReadBackbuffer. Windows-only (see CMakeLists.txt's FATAL_ERROR guard for non-Windows
// CNA_GRAPHICS_RENDERER=D3D9).
//
// This renderer never used the retired D3DCommon (docs/directx9-renderer.md design decision 12 --
// D3DFORMAT is a different enum space from DXGI_FORMAT, and D3D9 has no state objects at all).
// Unlike D3D11, D3D9 has no separate device/swap-chain split -- CreateDevice() creates the
// implicit swap chain (back buffer + optional depth-stencil) in the same call.

#include "CNA/Internal/Renderers/Common/IGraphicsRenderer.hpp"
#include "CNA/Internal/Renderers/Common/PlatformRendererSurfaceState.hpp"
#include "D3D9DefaultPoolResourceEXT.hpp"

#include <d3d9.h>
#include <wrl/client.h>

#include <array>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <vector>

namespace Microsoft::Xna::Framework::Graphics
{
    class TextureCollection;
}

namespace CNA::Internal::Renderers::DirectX9
{
    using Microsoft::WRL::ComPtr;

    class D3D9RenderTargetRenderer;
    class D3D9RenderTargetCubeRenderer;
    class D3D9ShaderCache;
#if defined(CNA_DIRECTX9_COMPILED_EFFECTS)
    class D3D9CompiledEffect;
    struct D3D9MojoShaderContextEXT;
#endif

    /// Narrow operation list for the checked D3D9 state/target/depth path.  This is
    /// deliberately not a general D3D9 interception layer: it exists both to centralize the
    /// release-build HRESULT policy and to give the D3D9 smoke shard deterministic, per-renderer
    /// fault injection without mocking IDirect3DDevice9.
    enum class D3D9NativeOperationEXT : std::uint8_t
    {
        SetRenderState,
        SetRenderTarget,
        SetDepthStencilSurface,
        CreateDepthStencilSurface,
        GetRenderTarget,
        GetDepthStencilSurface,
        GetBackBuffer,
        SetViewport,
        SetScissorRect,
        SetStreamSource,
        Count
    };

    /**
     * D3D9 graphics renderer (the DX9 plan). Implements IGraphicsRenderer on top of plain Direct3D 9
     * (Direct3DCreate9, not D3D9Ex -- design decision 2), targeting Microsoft's own XNA 4.0 Stock
     * Effects HLSL compiled to real vs_2_0/ps_2_0 bytecode (design decision 3/5), with the
     * project's stated goal of pixel-for-pixel indistinguishability from the original XNA 4.0
     * runtime, not mere feature parity.
     *
     * Phase D9-3 (device/present/device-lost) and D9-6 (render states) are fully closed: real
     * device creation using the game's actual requested back-buffer/depth-stencil format,
     * fullscreen flag, and swap interval (via the project owner-approved additive
     * GraphicsRendererCreateArgs extension -- see the DX9 plan's "IGraphicsRenderer boundary
     * problem" section) -- not the retired D3D11 renderer's hardcoded-format precedent, which was
     * fine there (parity, not authenticity) but would be a direct fidelity violation here.
     * Clear()/all 6 Clear* combos/Present()/ReadBackbuffer()/resize/the real XNA device-lost
     * lifecycle/render-state pushes are all real. Phase D9-4 (D3D9Buffers.hpp) adds real
     * vertex/index buffers. D9-82 adds the real BasicEffect-VertexColor-only
     * DrawColoredPrimitives/DrawIndexedColoredPrimitives path; full effect-aware DrawPrimitivesEx
     * dispatch and SpriteBatch still throw NotYetImplemented() naming their own follow-up task
     * (D9-82b/c, D9-90).
     */
    class DirectX9Renderer final : public IGraphicsRenderer
    {
        friend class D3D9VertexStreamsEXT;
    public:
        /**
         * @brief Reports the native multistream capability and preserves other capability answers.
         * @param capability Capability to query.
         * @return Whether the renderer implements the requested capability.
         */
        [[nodiscard]] bool SupportsCapability(CNA::GraphicsCapability capability) const override;
        /**
         * @brief Returns the native input-slot limit, bounded by XNA's sixteen slots.
         * @return Maximum number of vertex stream slots.
         */
        [[nodiscard]] int GetMaxVertexStreams() const override;
        // docs/runtime-renderer-selection.md design decision 9 / DX9 D9-100/D9-103: D3D9 is the one
        // renderer with a real capability structure to consult, so it is the one renderer that can
        // enforce GraphicsProfile ceilings honestly. These used to live as
        // #ifdef CNA_RENDERER_DIRECTX9 blocks inside Texture2D/Texture3D/TextureCube/GraphicsDevice.

        /**
         * @brief GraphicsProfile.Reach/HiDef texture-size ceiling (2048 / 4096).
         *
         * @param graphicsProfile GraphicsProfile ordinal (Reach = 0, HiDef = 1).
         * @return The maximum texture edge length for that profile.
         */
        [[nodiscard]] int GetMaxTextureSizeForProfileEXT(int graphicsProfile) const override;

        /**
         * @brief GraphicsProfile.Reach's own MaxRenderTargets = 1 ceiling.
         *
         * @param graphicsProfile GraphicsProfile ordinal (Reach = 0, HiDef = 1).
         * @return The maximum number of simultaneous render targets for that profile.
         */
        [[nodiscard]] int GetMaxRenderTargetsForProfileEXT(int graphicsProfile) const override;
        /**
         * @brief GraphicsProfile.Reach/HiDef cube-map edge ceiling.
         *
         * @param graphicsProfile GraphicsProfile ordinal (Reach = 0, HiDef = 1).
         * @return The maximum cube-map edge length for that profile.
         */
        [[nodiscard]] int GetMaxCubeSizeForProfileEXT(int graphicsProfile) const override;

        /**
         * @brief GraphicsProfile volume-texture ceiling; 0 for Reach, which has no volume textures.
         *
         * @param graphicsProfile GraphicsProfile ordinal (Reach = 0, HiDef = 1).
         * @return The maximum volume extent, or 0 when the profile has no volume textures at all.
         */
        [[nodiscard]] int GetMaxVolumeExtentForProfileEXT(int graphicsProfile) const override;


        explicit DirectX9Renderer(const GraphicsRendererCreateArgs& args);
        ~DirectX9Renderer() override;

        DirectX9Renderer(const DirectX9Renderer&) = delete;
        DirectX9Renderer& operator=(const DirectX9Renderer&) = delete;

        // ---- IGraphicsRenderer: pure virtual, real (trivial bookkeeping; no device needed) ----
        void GetViewportSize(int& width, int& height) override;
        /**
         * @brief Returns the physical backbuffer presentation rectangle.
         * @param x Receives the left edge.
         * @param y Receives the top edge.
         * @param width Receives the width.
         * @param height Receives the height.
         */
        void GetDefaultViewportRect(int& x, int& y, int& width, int& height) override;
        /**
         * @brief Converts window coordinates through the presentation rectangle.
         * @param windowX Horizontal client coordinate.
         * @param windowY Vertical client coordinate.
         * @param logX Receives the logical horizontal coordinate.
         * @param logY Receives the logical vertical coordinate.
         * @return True when both coordinate spaces have usable dimensions.
         */
        bool TransformWindowToLogical(float windowX, float windowY,
                                      float& logX, float& logY) const override;
        /**
         * @brief Converts logical coordinates to window client coordinates.
         * @param logX Logical horizontal coordinate.
         * @param logY Logical vertical coordinate.
         * @param windowX Receives the horizontal client coordinate.
         * @param windowY Receives the vertical client coordinate.
         * @return True when both coordinate spaces have usable dimensions.
         */
        bool TransformLogicalToWindow(float logX, float logY,
                                      float& windowX, float& windowY) const override;
        void SetVirtualResolution(int width, int height) override;
        void SetPresentationMode(int mode) override;
        void OnSurfaceChanged(const RendererSurfaceInfo& surface) override;
        /// D9-30/D9-33 (found empirically): GraphicsDevice::Reset() calls this so a
        /// GraphicsDeviceManager preference set AFTER this renderer's initial construction (the
        /// common case) still reaches a real, honored format -- see this method's own base-class
        /// doc comment (IGraphicsRenderer::UpdatePresentationFormatEXT) for the full rationale.
        /// Only updates the tracked fields; the actual device Reset() happens lazily from the next
        /// Present() via EnsureDeviceSize(), same timing EasyGL already uses for resize.
        void UpdatePresentationFormatEXT(int backBufferFormat, int depthStencilFormat, bool isFullScreen) override;

        // ---- IGraphicsRenderer: real (Phase D9-3, D9-31) ----
        void Clear(float r, float g, float b, float a) override;
        /// Clears the whole bound target even while the scissor test is enabled (XNA semantics).
        HRESULT ClearWholeTargetEXT(DWORD flags, D3DCOLOR color, float depth, DWORD stencil);
        void Present() override;
        /**
         * @brief Presents a selected backbuffer region through a native COPY swap chain.
         * @param region Validated source, original destination and borrowed native target.
         * @return True on submission or ordinary lost-device recovery; false when unsupported.
         */
        bool PresentRegionEXT(const RendererPresentRegionEXT& region) override;
        void ClearColorAndDepth(float r, float g, float b, float a, float depth) override;
        void ClearDepth(float depth) override;
        void ClearStencil(int stencil) override;
        void ClearDepthAndStencil(float depth, int stencil) override;
        void ClearColorAndStencil(float r, float g, float b, float a, int stencil) override;
        void ClearColorDepthAndStencil(float r, float g, float b, float a, float depth, int stencil) override;
        void ReadBackbuffer(int x, int y, int w, int h, uint8_t* pixels) override;

        // ---- IGraphicsRenderer: real (Phase D9-4, D9-40/D9-41) ----
        std::unique_ptr<IVertexBufferRenderer> CreateVertexBuffer(int vertex_capacity) override;
        std::unique_ptr<IIndexBufferRenderer> CreateIndexBuffer16(int index_capacity) override;
        // D9-41: explicitly overridden -- the IGraphicsRenderer default silently delegates to
        // CreateIndexBuffer16(), which would give a 32-bit index request a 16-bit buffer with no
        // error (D3D11's own DX-31 caught this exact silent-default trap; do not repeat it here).
        std::unique_ptr<IIndexBufferRenderer> CreateIndexBuffer32(int index_capacity) override;

        // ---- IGraphicsRenderer: real (Phase D9-5, D9-50/D9-51) ----
        std::unique_ptr<ITextureRenderer> CreateTexture(const ImageData& data) override;
        [[nodiscard]] RendererFormatVerdict ClassifySurfaceFormatEXT(
            int surfaceFormat) const override;
        /**
         * @brief Qualifies exact 2D target storage against the native device.
         * @param surfaceFormat Candidate SurfaceFormat ordinal.
         * @return Supported only when native storage and required usages are available.
         */
        [[nodiscard]] RendererFormatVerdict ClassifyRenderTargetFormatEXT(int surfaceFormat) const override;
        /**
         * @brief Qualifies exact cube target storage independently from 2D support.
         * @param surfaceFormat Candidate SurfaceFormat ordinal.
         * @return Supported only when the native cube format and required usages are available.
         */
        [[nodiscard]] RendererFormatVerdict ClassifyRenderTargetCubeFormatEXT(int surfaceFormat) const override;
        /**
         * @brief Creates a render target in a qualified native format.
         * @param w Width. @param h Height. @param depthFormat Depth ordinal.
         * @param preserveContents Preserve ordinary transitions. @param mipMap Allocate mips.
         * @param multiSampleCount Requested samples. @param surfaceFormat Surface format ordinal.
         * @return The native target, with exact transfer layout.
         */
        std::unique_ptr<IRenderTargetRenderer> CreateRenderTarget2DEXT(
            int w, int h, int depthFormat, bool preserveContents, bool mipMap,
            int multiSampleCount, int surfaceFormat) override;
        /**
         * @brief Creates a cube target in a qualified native format; cube MSAA remains zero.
         * @param size Face extent. @param depthFormat Depth ordinal.
         * @param preserveContents Preserve ordinary transitions. @param mipMap Allocate mips.
         * @param multiSampleCount Requested samples. @param surfaceFormat Surface format ordinal.
         * @return The native cube target.
         */
        std::unique_ptr<IRenderTargetCubeRenderer> CreateRenderTargetCubeEXT(
            int size, int depthFormat, bool preserveContents, bool mipMap,
            int multiSampleCount, int surfaceFormat) override;
        /// Whether the device linearly filters a sampled half-float texture: the HalfVector4
        /// storage exists and CheckDeviceFormat with D3DUSAGE_QUERY_FILTER accepts it.
        [[nodiscard]] bool SupportsHalfFloatTextureLinearFilteringEXT() const override;
        [[nodiscard]] RendererFormatVerdict ClassifyTextureCubeFormatEXT(
            int surfaceFormat) const override;
        [[nodiscard]] RendererFormatVerdict ClassifyTexture3DFormatEXT(
            int surfaceFormat) const override;
        [[nodiscard]] bool IsCompressedCubeTransferFormatEXT(
            int surfaceFormat) const override;
        /// D9-51: CubeMap creation is gated on the real D3DCAPS9 (D3DPTEXTURECAPS_CUBEMAP) queried
        /// at device-creation time -- returns nullptr (IGraphicsRenderer's own "unsupported"
        /// convention) rather than assuming support, unlike CreateTexture() above.
        std::unique_ptr<ITextureCubeRenderer> CreateTextureCube(int size, bool mipMap, int surfaceFormat) override;
        /// D9-51: Volume-texture creation is gated on D3DCAPS9::MaxVolumeExtent (see this same
        /// plan note on D3D9Texture3DRenderer's own class doc comment) -- returns nullptr when the
        /// device reports no volume-texture support.
        std::unique_ptr<ITexture3DRenderer> CreateTexture3D(int w, int h, int depth, bool mipMap, int surfaceFormat) override;
        /**
         * @brief Creates a Color render target backed by D3DPOOL_DEFAULT resources.
         *
         * A mipmapped target allocates and regenerates its full chain. D3D9 preserves native
         * target contents across ordinary target switches; the shared GraphicsDevice layer clears
         * `DiscardContents` targets when they are bound. No target content survives device Reset.
         *
         * @param w Width in pixels.
         * @param h Height in pixels.
         * @param depthFormat XNA depth-stencil format ordinal.
         * @param preserveContents Whether ordinary target switches must retain prior contents.
         * @param mipMap Whether to allocate and regenerate a complete mip chain.
         * @param multiSampleCount Requested sample count, clamped to native support.
         * @return The native Direct3D 9 render-target renderer.
         */
        std::unique_ptr<IRenderTargetRenderer> CreateRenderTarget2D(int w, int h, int depthFormat,
                                                                    bool preserveContents = false, bool mipMap = false,
                                                                    int multiSampleCount = 0) override;
        /// D9-53: real D3D9RenderTargetCubeRenderer. MSAA deliberately unsupported for cube render
        /// targets -- `multiSampleCount` is accepted for signature compatibility and silently
        /// ignored.
        std::unique_ptr<IRenderTargetCubeRenderer> CreateRenderTargetCube(int size, int depthFormat,
                                                                          bool preserveContents = false,
                                                                          bool mipMap = false,
                                                                          int multiSampleCount = 0) override;
        /// D9-53: explicitly overridden -- IGraphicsRenderer's own default
        /// (`if (rt) rt->BindAsRenderTargetFace(face); else SetRenderTarget2D(nullptr);`) never
        /// actually calls a bound cube target's own UnbindAsRenderTarget() on the unbind path (it
        /// calls SetRenderTarget2D(nullptr) instead, which only restores the back buffer via
        /// currentCustomRT_'s own 2D-only tracking -- a cube-face bind never sets that field, so
        /// the default would silently leave the device pointed at a stale/destroyed cube face
        /// surface). Found empirically via this renderer's own Check T (DirectX9_Smoke); tracked here
        /// via a second, cube-specific currentCustomCubeRT_ field so unbinding genuinely restores
        /// the device's default back-buffer/depth-stencil surfaces.
        void SetRenderTargetCubeFace(IRenderTargetCubeRenderer* rt, int face) override;
        /// D9-54: real MRT via SetRenderTarget(i, surface), i=0..count-1, capped and validated
        /// against the real D3DCAPS9::NumSimultaneousRTs (design decision 13: an over-request
        /// THROWS a named error rather than silently degrading to fewer targets -- the exact
        /// invisible-capability trap the retired D3D11 renderer accepted but this
        /// authenticity-focused renderer deliberately does not). DirectX 9 render targets are
        /// D3DFMT_A8B8G8R8 or its A8R8G8B8 stand-in (ResolveStorageFormatEXT()), so design decision
        /// 13's "same bit depth" requirement is always trivially satisfied -- nothing to actively
        /// enforce. No independent per-target blending exists either (ApplyBlendState() is a
        /// single global SetRenderState() sequence) -- also trivially satisfied.
        void SetRenderTargets(const RenderTargetBindingDescriptor* renderTargets,
                              int count) override;

        /**
         * @brief Fills only the selected newly bound color attachments.
         * @param colorSlots Bit mask of bound color slots; zero does nothing.
         * @param r Red component in [0,1].
         * @param g Green component in [0,1].
         * @param b Blue component in [0,1].
         * @param a Alpha component in [0,1].
         */
        void DiscardRenderTargetColorsEXT(
            unsigned int colorSlots, float r, float g, float b, float a) override;

        /// D9-55: real D3D9OcclusionQueryRenderer (`IDirect3DQuery9`, `D3DQUERYTYPE_OCCLUSION`).
        /// Gated on the device genuinely supporting the query type (`CreateQuery(type, nullptr)`,
        /// the official D3D9 support-probe idiom) -- returns nullptr (the `IGraphicsRenderer`-wide
        /// "unsupported" convention) rather than assuming support.
        std::unique_ptr<IOcclusionQueryRenderer> CreateOcclusionQuery() override;
        /**
         * @brief Finds the first hardware-supported sample count in Refresh candidate order.
         * @param format Native color format queried through CheckDeviceMultiSampleType.
         * @param requested Preferred count, capped at 16; values <=1 disable multisampling.
         * @return First supported integer candidate while descending to 2, or 0 if none works.
         */
        [[nodiscard]] int ClampMultiSampleCountEXT(D3DFORMAT format, int requested) const;
        /// D9-53: restores the device's own default back-buffer/depth-stencil surfaces -- called by
        /// SetRenderTarget2D(nullptr) and by a D3D9RenderTargetRenderer/D3D9RenderTargetCubeRenderer's
        /// own UnbindAsRenderTarget(). CNAEXT.
        void RestoreBackBufferRenderTargetEXT();
        /// Atomically switches all active D3D9 render-target slots, the depth
        /// surface, and viewport.  A failed transition restores the captured native binding when
        /// possible; if rollback cannot be proven, rendering is blocked until a later successful
        /// target transition.  Used only by the D3D9 render-target implementations.
        void BindRenderTargetSurfacesEXT(IDirect3DSurface9* const* colorSurfaces, int colorCount,
                                         IDirect3DSurface9* depthStencilSurface,
                                         int depthStencilFormat, int width, int height,
                                         const char* context);
        /// Checked creation wrapper used only for render-target depth surfaces.
        /// It guarantees a failed call leaves the supplied output slot null and maps device-lost
        /// results through this renderer's established lost-device lifecycle.
        void CreateDepthStencilSurfaceEXT(UINT width, UINT height, D3DFORMAT format,
                                          D3DMULTISAMPLE_TYPE multiSample, DWORD quality,
                                          BOOL discard, IDirect3DSurface9** surface,
                                          const char* context);

        // ---- IGraphicsRenderer: pure virtual, NotYetImplemented until later D3D9 tasks land ----
        void SetDepthTestEnabled(bool enabled) override;
        void SetDepthWriteEnabled(bool enabled) override;
        /// D9-82: real -- BasicEffect with VertexColorEnabled=true/DiffuseColor=white/fog disabled/
        /// no texture/no lighting (matches every other renderer's own DrawColoredPrimitives scope),
        /// via the real "BasicEffect_VSBasicVcNoFog"/"BasicEffect_PSBasicNoFog" shader pair
        /// (D9-80's dispatch tables) and D9-72's real register layout. This convenience path is
        /// stride 16 (VertexPositionColor); general stock-effect dispatch uses DrawPrimitivesEx.
        void DrawColoredPrimitives(const IVertexBufferRenderer& vb,
                                   const Matrix& world, const Matrix& view, const Matrix& projection,
                                   PrimitiveType primitive, int primitiveCount) override;
        /// D9-82: indexed counterpart of `DrawColoredPrimitives` above -- same scope.
        void DrawIndexedColoredPrimitives(const IVertexBufferRenderer& vb, const IIndexBufferRenderer& ib,
                                          const Matrix& world, const Matrix& view, const Matrix& projection,
                                          PrimitiveType primitive, int primitiveCount) override;
        /// D9-82b-f: real effect-aware dispatch for all 5 XNA Stock Effects (`BasicEffect`/
        /// `AlphaTestEffect`/`DualTextureEffect`/`EnvironmentMapEffect`/`SkinnedEffect`). See
        /// `D3D9EffectDraw.cpp`'s own header comment for the exact per-effect `ShaderIndex`
        /// coverage/gaps.
        void DrawPrimitivesEx(const IVertexBufferRenderer& vb,
                              const Matrix& world, const Matrix& view, const Matrix& projection,
                              PrimitiveType primitive, int primitiveCount,
                              const GpuDrawParams& params) override;
        /// D9-82b: indexed counterpart of `DrawPrimitivesEx` above -- same scope.
        void DrawIndexedPrimitivesEx(const IVertexBufferRenderer& vb, const IIndexBufferRenderer& ib,
                                     const Matrix& world, const Matrix& view, const Matrix& projection,
                                     PrimitiveType primitive, int primitiveCount,
                                     const GpuDrawParams& params) override;
        /// D9-83: real hardware instancing via `SetStreamSourceFreq` (`D3DSTREAMSOURCE_INDEXEDDATA`/
        /// `INSTANCEDATA`), indexed-only (matches this method's own base-class signature). Uses
        /// CNA's own CNAEXT `Instanced3D` shader (`shaders/cna/Instanced3D.hlsl`) -- real XNA has no
        /// per-instance-aware Stock Effect vertex shader at all, so this is not effect-aware and
        /// does not dispatch through `DrawPrimitivesExImpl()`. Falls back to
        /// `DrawIndexedPrimitivesEx()` when the bound set has no per-instance stream
        /// (`FirstInstanceStream(params) == nullptr`). Defined in
        /// `D3D9InstancedDraw.cpp`.
        void DrawInstancedPrimitivesEx(const IVertexBufferRenderer& vb, const IIndexBufferRenderer& ib,
                                       const Matrix& world, const Matrix& view, const Matrix& projection,
                                       PrimitiveType primitive, int primitiveCount, int instanceCount,
                                       const GpuDrawParams& params) override;
        std::unique_ptr<ISpriteBatchRenderer> CreateSpriteBatch() override;

        /// D9-111/D9-112 (Phase D9-11): real runtime D3DCompile() custom ShaderEffect. Compile
        /// target follows the current GraphicsProfile (D9-100): vs_3_0/ps_3_0 under HiDef,
        /// vs_2_0/ps_2_0 under Reach. Contract: construct, then compile immediately if both
        /// sources are non-empty.
        std::unique_ptr<IEffectRenderer> CreateEffectRenderer(const std::string& vertSrc,
                                                             const std::string& fragSrc) override;

        /**
         * @brief Reports HLSL as the source dialect consumed by this renderer's `ShaderEffect`.
         *
         * @return `ShaderDialectEXT::Hlsl`.
         */
        [[nodiscard]] ShaderDialectEXT GetShaderDialectEXT() const override;

        /**
         * @brief Reports the HLSL stages accepted by the runtime D3DCompile path.
         *
         * @param language `ShaderLanguageEXT` ordinal.
         * @param stage `ShaderStageEXT` ordinal.
         * @return True for HLSL vertex and fragment stages; otherwise false.
         */
        [[nodiscard]] bool SupportsShaderLanguageEXT(int language, int stage) const override;

        /**
         * @brief Reports that supplied `ShaderEffect` HLSL determines the executed shaders.
         *
         * @return True.
         */
        [[nodiscard]] bool ExecutesShaderEffectSourceEXT() const override;

#if defined(CNA_DIRECTX9_COMPILED_EFFECTS)
        /** @brief Creates a compiled XNA effect using its native D3D9 shader tokens. */
        std::unique_ptr<ICompiledEffectRuntime> CreateCompiledEffect(
            const std::uint8_t* effectCode, std::size_t effectCodeBytes) override;

        /** @brief Reports compiled effects only in the conformance-gated opt-in build. */
        [[nodiscard]] bool SupportsCompiledEffects() const override { return true; }

        /** @brief Returns the renderer-wide compiled-effect shader/register context. */
        CNAEXT D3D9MojoShaderContextEXT* GetMojoShaderContextEXT();

        /** @brief Returns a weak token that expires before this renderer can be dereferenced. */
        [[nodiscard]] std::weak_ptr<void> GetLifetimeTokenEXT() const noexcept
        {
            return lifetimeToken_;
        }

        /**
         * @brief Draws with the currently applied compiled-effect pass.
         * @param fallback Primary vertex buffer used when @p params has no explicit stream list.
         * @param indexBuffer Optional index buffer.
         * @param primitive Primitive topology.
         * @param primitiveCount Number of primitives.
         * @param instanceCount Number of instances; one for an ordinary draw.
         * @param params Complete public draw parameters and stream bindings.
         * @param runtime Applied compiled-effect runtime.
         * @param spriteBatchSlotZeroTexture Optional SpriteBatch source overriding pixel slot zero.
         * @param spriteBatchTextures Optional public texture collection for unassigned pixel slots.
         */
        CNAEXT void DrawCompiledEffectEXT(
            const IVertexBufferRenderer& fallback,
            const IIndexBufferRenderer* indexBuffer,
            PrimitiveType primitive,
            int primitiveCount,
            int instanceCount,
            const GpuDrawParams& params,
            ICompiledEffectRuntime& runtime,
            const ITextureRenderer* spriteBatchSlotZeroTexture = nullptr,
            const Microsoft::Xna::Framework::Graphics::TextureCollection*
                spriteBatchTextures = nullptr);
#endif

        // ---- IGraphicsRenderer: real (D9-30/D9-6 -- GraphicsDevice's own constructor unconditionally
        // pushes BlendState::Opaque/DepthStencilState::Default/RasterizerState::CullCounterClockwise
        // and the viewport right after construction (Task 896/955, UpdateViewportFromWindow()), so
        // none of these can stay throwing stubs once a real device exists -- found empirically: the
        // basic Game/GraphicsDeviceManager construction path does not even complete without them.
        // design decision 11: render state, not state objects -- plain SetRenderState() sequences,
        // using the D9-21 D3D9StateMapping tables; nothing to cache. ) ----
        void SetViewport(int x, int y, int w, int h, float minDepth, float maxDepth) override;
        void ApplyBlendState(int colorSrcBlend, int alphaSrcBlend,
                              int colorDstBlend, int alphaDstBlend,
                              int colorBlendFunc, int alphaBlendFunc,
                             const BlendWriteState& writeState) override;
        void SetBlendFactor(float r, float g, float b, float a) override;
        void ApplyDepthStencilState(bool depthEnable, bool depthWriteEnable,
                                     int depthFunc,
                                     bool stencilEnable, int stencilFunc,
                                     int stencilPass, int stencilFail, int stencilDepthFail,
                                     int stencilMask, int stencilWriteMask, int referenceStencil,
                                     bool twoSidedStencilMode,
                                     int ccwStencilFunc, int ccwStencilPass,
                                     int ccwStencilFail, int ccwStencilDepthFail) override;
        void SetReferenceStencil(int value) override;
        void ApplyRasterizerState(int cullMode, int fillMode,
                                  bool scissorTestEnable,
                                  float depthBias = 0.0f,
                                  float slopeScaleDepthBias = 0.0f) override;
        /**
         * @brief Writes RasterizerState.MultiSampleAntiAlias as D3DRS_MULTISAMPLEANTIALIAS.
         *
         * @param enabled Whether multisample rasterization is enabled.
         */
        void ApplyRasterizerMultiSampleState(bool enabled) override;
        void SetScissorRect(int x, int y, int w, int h) override;
        /// D9-53: real -- see D3D9RenderTargetRenderer/D3D9RenderTargetCubeRenderer's own
        /// Bind/UnbindAsRenderTarget() for what actually changes on the device. Moved out of the
        /// "silently-empty-default" stub section below now that render targets exist to bind.
        void SetRenderTarget2D(IRenderTargetRenderer* rt) override;
        /// D9-63: real -- plain `SetSamplerState()` sequences (design decision 11: no D3D9 sampler
        /// state objects exist to cache), using the `D9-21` `D3D9StateMapping` tables
        /// (`TextureFilterToD3D9()`'s own `D3D9FilterTriple`, `TextureAddressModeToD3D9()`). Moved
        /// out of the "silently-empty-default" stub section below now that `D9-50`'s real textures
        /// exist to sample -- previously listed there since nothing forced it in early the way
        /// `ApplyBlendState`/`ApplyDepthStencilState`/`ApplyRasterizerState` were.
        void ApplySamplerState(int slot, int filter, int addressU, int addressV, int maxAnisotropy) override;
        void ApplySamplerMipState(int slot, int maxMipLevel, float lodBias) override;
        void ApplySamplerAddressW(int slot, int addressW) override;

        // ---- IGraphicsRenderer: silently-empty-default virtuals, explicitly loud until real ----
        // (D9-11's own distinction: these have a `{}` default on IGraphicsRenderer itself, so an
        // un-overridden call would silently no-op instead of failing -- override each so a missing
        // capability is a build-time-enforced, loud runtime failure instead. NOTE: this list
        // originally missed ApplyBlendState/ApplyDepthStencilState/ApplyRasterizerState/
        // ApplySamplerState -- their `{}` default spans multiple lines, so a single-line `grep
        // 'virtual.*{}$'` (D9-11's own suggested method) does not find them. All 4 are real above now
        // (the first 3 forced in early by GraphicsDevice's own constructor; ApplySamplerState by
        // D9-63, once D9-50's real textures existed to make it meaningful).
        /**
         * @brief Applies a requested XNA presentation interval through a D3D9 device reset.
         *
         * @param interval Requested interval: zero for immediate, one for one vertical retrace,
         *                 or two for two vertical retraces.
         */
        void SetSwapInterval(int interval) override;
        /**
         * @brief Returns the presentation interval most recently requested by the XNA layer.
         *
         * @return The requested interval, before any device-capability fallback.
         */
        CNAEXT [[nodiscard]] int GetSwapIntervalEXT() const override { return swapInterval_; }
        void SetContextRecoveryEnabled(bool enabled) override;
        void SetStringMarkerEXT(const char* marker) override;
        void DebugSimulateContextLoss() override;
        void DebugRestoreContext() override;

        // Every other IGraphicsRenderer virtual (e.g. CreateOcclusionQuery, CreateTexture3D)
        // already has a throwing or harmlessly-inert default on the base interface -- left
        // un-overridden here on purpose (DX9 D9-11): inheriting "throws" is fine, only
        // inheriting silence is the trap.

        /// Exposes the real IDirect3DDevice9 for tests/diagnostics and later D3D9 renderer files
        /// (buffers/textures/draws) that need it without duplicating this renderer's own device-
        /// creation path (CNAEXT).
        [[nodiscard]] IDirect3DDevice9* GetDeviceEXT() const { return device_.Get(); }
        /// Exposes the real D3DCAPS9 queried at device-creation time (CNAEXT, D9-32 profile
        /// enforcement and diagnostics/tests both need this without re-querying).
        [[nodiscard]] const D3DCAPS9& GetCapsEXT() const { return caps_; }
        /// Exposes whether this renderer currently considers its device lost (CNAEXT, D9-34
        /// diagnostics/tests). Mirrors GraphicsDevice::GraphicsDeviceStatus at the renderer level.
        [[nodiscard]] bool IsDeviceLostEXT() const { return deviceLost_; }
        /**
         * @brief Reports whether the native device currently accepts drawing.
         * @return True when the device has not been lost.
         */
        [[nodiscard]] bool CanBeginDrawEXT() const override { return !deviceLost_; }
        /** @brief `D3DSAMP_MIPMAPLODBIAS`. @return Whether a device exists. */
        [[nodiscard]] bool AppliesSamplerLevelOfDetailBiasEXT() const override
        {
            return device_ != nullptr;
        }
        /** @brief CNA's SM3 PBR shaders. @return Whether a device exists. */
        [[nodiscard]] bool ShadesPbrEffectEXT() const override { return device_ != nullptr; }
        /** @brief CNA's SM3 skinned PBR shaders. @return Whether a device exists. */
        [[nodiscard]] bool ShadesSkinnedPbrEffectEXT() const override { return device_ != nullptr; }
        /** @brief `D3DRS_MULTISAMPLEMASK`. @return Supported with a device. */
        [[nodiscard]] CNA::RendererFeatureSupport MultiSampleMaskSupportEXT() const override
        {
            return device_ != nullptr ? CNA::RendererFeatureSupport::Supported
                                      : CNA::RendererFeatureSupport::Unsupported;
        }
        /** @brief `GetRenderTargetData` into a system-memory surface. @return Whether a device exists. */
        [[nodiscard]] bool ReadsBackRenderTargetsEXT() const override { return device_ != nullptr; }
        /// CNA's SM3 stock-extension and PBR shaders sample the full shared shadow contract:
        /// single/cascaded directional maps plus point-cube and spot-map shadows.
        [[nodiscard]] bool SupportsShadowSamplingEXT() const override
        {
            return device_ != nullptr &&
                   caps_.VertexShaderVersion >= static_cast<DWORD>(D3DVS_VERSION(3, 0)) &&
                   caps_.PixelShaderVersion >= static_cast<DWORD>(D3DPS_VERSION(3, 0)) &&
                   (caps_.TextureCaps & D3DPTEXTURECAPS_CUBEMAP) != 0;
        }
        /**
         * @brief Polls device recovery and applies pending resizes before the next Draw.
         * @return True when the native device is ready to draw.
         */
        [[nodiscard]] bool TryBeginDrawEXT() override;
        /// Throws when a preceding checked state/target operation left GPU state unproven.  This
        /// keeps a caller that catches the original exception from drawing or clearing into stale
        /// state; a complete successful application of the affected state category (or target
        /// transition) makes rendering available again.
        ///
        /// Also opens the native scene. Microsoft's runtime fails every draw outside
        /// BeginScene()/EndScene() with D3DERR_INVALIDCALL; Wine and DXVK draw anyway. The scene
        /// stays open until Present() or Reset(), so a frame normally has one.
        void EnsureRenderReadyEXT() const;

        /// Test-only control surface for the narrow checked-HRESULT wrappers.  Injection is
        /// instance-local, one-shot, and is consumed before the real native call, so it cannot
        /// perturb other tests or a later renderer instance.
        void InjectNextNativeFailureEXT(D3D9NativeOperationEXT operation, HRESULT result);
        void ClearNativeFailureInjectionEXT();
        [[nodiscard]] bool HasNativeFailureInjectionEXT() const;
        [[nodiscard]] std::uint64_t GetNativeCallCountEXT(D3D9NativeOperationEXT operation) const;

        /// D9-56: true when this device requires power-of-2 texture dimensions UNCONDITIONALLY
        /// (`D3DPTEXTURECAPS_POW2` set, `D3DPTEXTURECAPS_NONPOW2CONDITIONAL` NOT set) -- an NPOT
        /// `CreateTexture()` call would genuinely fail on such hardware. `false` on this dev
        /// environment's DXVK device (reports full, unconditional NPOT support). CNAEXT -- feeds
        /// Phase D9-10's Reach/HiDef capability table (XNA's `Reach` profile forbids NPOT textures
        /// outright on hardware that reports this).
        [[nodiscard]] bool RequiresPowerOfTwoTexturesEXT() const
        {
            return (caps_.TextureCaps & D3DPTEXTURECAPS_POW2) &&
                   !(caps_.TextureCaps & D3DPTEXTURECAPS_NONPOW2CONDITIONAL);
        }
        /// D9-56: true when NPOT textures are supported only CONDITIONALLY (`D3DPTEXTURECAPS_POW2`
        /// AND `D3DPTEXTURECAPS_NONPOW2CONDITIONAL` both set) -- real D3D9 semantics: such an NPOT
        /// texture must have no mip chain and may only use `D3DTADDRESS_CLAMP` (never `WRAP`/
        /// `MIRROR`) on both axes. `false` on this dev environment's DXVK device. CNAEXT -- feeds
        /// Phase D9-10 (this is exactly the cap XNA's `Reach` profile's own "no wrapping on NPOT"
        /// restriction is modeling). Enforcing this against a real `SamplerState`/draw call is
        /// `D9-10`/`D9-82`'s own job -- no draw/sampler path exists yet to enforce it against.
        [[nodiscard]] bool NonPowerOfTwoRequiresClampAddressingEXT() const
        {
            return (caps_.TextureCaps & D3DPTEXTURECAPS_POW2) &&
                   (caps_.TextureCaps & D3DPTEXTURECAPS_NONPOW2CONDITIONAL);
        }

        /// D9-40: registers a live D3DPOOL_DEFAULT resource (a buffer, later a render target) so
        /// PerformResetRecovery() can release it before Reset(). Raw, non-owning -- the resource
        /// object's own lifetime is owned by its caller (VertexBuffer/IndexBuffer/...), not this
        /// renderer. CNAEXT.
        void RegisterDefaultPoolResourceEXT(ID3D9DefaultPoolResourceEXT* resource);
        /// D9-40: unregisters a resource (called from its destructor). CNAEXT.
        void UnregisterDefaultPoolResourceEXT(ID3D9DefaultPoolResourceEXT* resource);

    private:
        friend class D3D9SpriteBatchRenderer;
        Rectangle spriteViewport_;
        void GetLogicalSizeEXT(int& width, int& height) const;
        void GetPresentedRectEXT(int& x, int& y, int& width, int& height) const;
        void RestorePresentationViewportEXT();
#if defined(CNA_DIRECTX9_COMPILED_EFFECTS)
        friend class D3D9CompiledEffect;
#endif
        std::shared_ptr<void> lifetimeToken_ = std::make_shared<int>(0);

        void CreateDeviceResources(const GraphicsRendererCreateArgs& args);
        /// D9-33/D9-34: (re)builds currentPresentParams_ from the tracked width_/height_/format/
        /// fullscreen/swap-interval fields -- shared by construction, resize, and device-lost
        /// recovery, all of which need the identical D3DPRESENT_PARAMETERS shape.
        D3DPRESENT_PARAMETERS BuildPresentParameters() const;
        /**
         * @brief Resets the D3D9 device with a fallback from unavailable exclusive fullscreen.
         *
         * @param parameters Requested presentation parameters; updated to the applied windowed
         *                   fallback when exclusive mode is refused.
         * @return The final IDirect3DDevice9::Reset result.
         */
        HRESULT ResetDeviceWithPresentationFallbackEXT(D3DPRESENT_PARAMETERS& parameters);
        /// D9-33: D3D9 has no ResizeBuffers -- a window resize (or a presentation-format change
        /// reported via UpdatePresentationFormatEXT()) is a device Reset() with updated
        /// width_/height_/format fields. Called lazily from Present() (checked every Present()
        /// rather than reacting to an OS resize event) when the platform surface's actual pixel
        /// size no longer matches what the device was created/last reset at, OR presentationDirty_
        /// was set.
        void EnsureDeviceSize();
        /// D9-34: real XNA device-lost lifecycle. Called every Present() while deviceLost_ is true.
        /// Polls TestCooperativeLevel(): D3DERR_DEVICELOST -> still lost, do nothing more this
        /// frame; D3DERR_DEVICENOTRESET -> fire DeviceResetting, Reset(), restore the viewport,
        /// fire DeviceReset, clear deviceLost_.
        void PollDeviceLost();
        /// Opens the native scene unless it is open; see EnsureRenderReadyEXT().
        void BeginSceneEXT() const;
        /// Closes the open native scene, which neither Present() nor Reset() may meet.
        void EndSceneEXT();

        /// D9-34/D9-40: the actual Resetting->Reset()->Reset event sequence, shared by the real
        /// TestCooperativeLevel()-driven path (PollDeviceLost()) and DebugRestoreContext()'s
        /// simulated one (which skips the TestCooperativeLevel wait since nothing really lost the
        /// device -- Reset() itself is real either way). Releases every registered
        /// D3DPOOL_DEFAULT resource (defaultPoolResources_) before Reset() -- each one recreates
        /// its own object lazily on next use, same real XNA/D3D9 behavior as a DYNAMIC
        /// VertexBuffer needing its content re-filled after DeviceReset.
        void PerformResetRecovery();
        /// D9-34: throws Microsoft::Xna::Framework::Graphics::DeviceLostException if the device is
        /// currently lost -- called at the top of every rendering entry point (Clear/ClearX/
        /// ReadBackbuffer), matching real XNA's behavior of refusing to render to a lost device.
        void ThrowIfDeviceLost() const;
        void MarkDeviceLostFromScopedFailureEXT();
        [[noreturn]] void ThrowScopedFailureEXT(const char* operation, HRESULT hr,
                                                const std::string& detail = {});
        void SetRenderStateCheckedEXT(D3DRENDERSTATETYPE state, DWORD value,
                                      unsigned int safetyBit, const char* context);
        void SetViewportCheckedEXT(const D3DVIEWPORT9& viewport, unsigned int safetyBit,
                                   const char* context);
        void SetScissorRectCheckedEXT(const RECT& rect, unsigned int safetyBit,
                                      const char* context);
        [[nodiscard]] HRESULT InvokeSetRenderTargetEXT(DWORD slot, IDirect3DSurface9* surface);
        [[nodiscard]] HRESULT InvokeSetDepthStencilSurfaceEXT(IDirect3DSurface9* surface);
        [[nodiscard]] HRESULT InvokeGetRenderTargetEXT(DWORD slot, IDirect3DSurface9** surface);
        [[nodiscard]] HRESULT InvokeGetDepthStencilSurfaceEXT(IDirect3DSurface9** surface);
        [[nodiscard]] HRESULT InvokeGetBackBufferEXT(IDirect3DSurface9** surface);
        [[nodiscard]] HRESULT InvokeSetViewportEXT(const D3DVIEWPORT9& viewport);
        [[nodiscard]] HRESULT InvokeSetScissorRectEXT(const RECT& rect);
        [[nodiscard]] HRESULT InvokeCreateDepthStencilSurfaceEXT(
            UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE multiSample,
            DWORD quality, BOOL discard, IDirect3DSurface9** surface);
        [[nodiscard]] HRESULT TakeInjectedResultEXT(D3D9NativeOperationEXT operation);
        void MarkStateUnsafeEXT(unsigned int safetyBit);
        void MarkStateKnownEXT(unsigned int safetyBit);
        /// D9-53: re-queries and caches the device's own implicit default depth-stencil surface
        /// (defaultDepthStencilSurface_) -- must run immediately after device creation/Reset(),
        /// while it is still the currently-bound one (before any custom render target ever gets
        /// bound), since IDirect3DDevice9::GetDepthStencilSurface() only ever returns whichever
        /// surface is CURRENTLY bound, with no separate "get the implicit one" query. Null (cleared)
        /// when no depth format was requested, matching the back buffer having no depth (Check J).
        void CacheDefaultDepthStencilSurfaceEXT();
        /// D9-82: returns (creating + caching on first request) the real IDirect3DVertexDeclaration9
        /// for `strideInBytes`, using D3D9VertexDeclarations.hpp's own stride-keyed
        /// D3DVERTEXELEMENT9 tables. Throws if `strideInBytes` is not one of the established
        /// fallback layouts. Not a D3DPOOL_DEFAULT resource -- vertex declarations survive Reset() unaffected
        /// (real D3D9 semantics), so this cache is never invalidated/re-registered.
        IDirect3DVertexDeclaration9* GetOrCreateVertexDeclarationEXT(std::size_t strideInBytes);
        /// Returns the buffer's translated public declaration, falling back to the legacy
        /// stride-keyed declaration only for internal buffers that do not carry one.
        IDirect3DVertexDeclaration9* GetOrCreateVertexDeclarationEXT(
            const IVertexBufferRenderer& buffer, std::size_t strideInBytes);
        /** @brief Caches a combined declaration by all stream, offset, type and semantic bytes. */
        IDirect3DVertexDeclaration9* GetOrCreateStreamDeclarationEXT(
            const IVertexBufferRenderer& buffer, const GpuDrawParams& params,
            bool instanceMatrix = false);
        /// D9-82b: shared entry point for `DrawPrimitivesEx`/`DrawIndexedPrimitivesEx` -- `ib` is
        /// null for the non-indexed call. Selects which Stock Effect `params` indicates (a flag
        /// priority-cascade) and dispatches
        /// to that effect's own draw helper; throws a named not-yet-implemented for effects whose
        /// row hasn't landed yet. D3D9 PBR porting task: `params.pbr` is checked FIRST, ahead of
        /// every Stock Effect flag (mirrors `EasyGLRenderer::SelectProgram()`'s own identical
        /// priority), routing to `DrawPbrEffectEXT()` -- not a Stock Effect at all. The `skinned`
        /// branch also special-cases stride 56 (`DrawSkinnedVertexColorEXT()`, CNA's own
        /// vertex-color-on-skinned-mesh extension) ahead of the real `SkinnedEffect` dispatch.
        /// Defined in `D3D9EffectDraw.cpp`.
        void DrawPrimitivesExImpl(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                                  const Matrix& world, const Matrix& view, const Matrix& projection,
                                  PrimitiveType primitive, int primitiveCount,
                                  const GpuDrawParams& params);
        /// D9-82b: real `BasicEffect` dispatch -- computes `ShaderIndex` from `params` (with the
        /// `oneLight` derivation `D9-81`'s corrected note describes), selects/creates the matching
        /// shader pair via `D9-80`'s dispatch tables + `D9-74`'s shader cache, uploads every named
        /// constant that variant's own `D9-72` register table declares, binds textures/vertex
        /// declaration, and issues the draw. Throws for combinations with no matching CNA vertex
        /// layout (see `D3D9EffectDraw.cpp`'s own header comment for the exact supported set).
        /// Defined in `D3D9EffectDraw.cpp`.
        void DrawBasicEffectEXT(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                                std::size_t stride, const Matrix& world, const Matrix& view,
                                const Matrix& projection, PrimitiveType primitive, int primitiveCount,
                                const GpuDrawParams& params);
        /// CNAEXT point/spot-light variant for lit BasicEffect and SkinnedEffect draws. The
        /// original XNA bytecode remains selected whenever no punctual source is active. Defined in
        /// `D3D9BasicPunctualDraw.cpp`.
        void DrawBasicPunctualEffectEXT(const IVertexBufferRenderer& vb,
                                        const IIndexBufferRenderer* ib, std::size_t stride,
                                        const Matrix& world, const Matrix& view,
                                        const Matrix& projection, PrimitiveType primitive,
                                        int primitiveCount, const GpuDrawParams& params);
        /// D9-82c: real `AlphaTestEffect` dispatch -- same shape as `DrawBasicEffectEXT`, simpler
        /// (no lighting, always textured). `isEqNe` sourced losslessly from
        /// `params.alphaTest[1] (tolerance) > 0` per `D9-81`'s own finding. Defined in
        /// `D3D9EffectDraw.cpp`.
        void DrawAlphaTestEffectEXT(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                                    std::size_t stride, const Matrix& world, const Matrix& view,
                                    const Matrix& projection, PrimitiveType primitive, int primitiveCount,
                                    const GpuDrawParams& params);
        /// D9-82d: real `DualTextureEffect` dispatch -- two-sampler draw (`texture0`/`texture1` ->
        /// `Texture`/`Texture2`). Uses the caller's translated stride-28 or vertex-colour stride-32
        /// declaration because `DualTextureEffect.fx`'s real inputs require two distinct texture
        /// coordinates. Defined in `D3D9EffectDraw.cpp`.
        void DrawDualTextureEffectEXT(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                                      std::size_t stride, const Matrix& world, const Matrix& view,
                                      const Matrix& projection, PrimitiveType primitive, int primitiveCount,
                                      const GpuDrawParams& params);
        /// D9-82e: real `EnvironmentMapEffect` dispatch -- cube-map sampling (`envMap` ->
        /// `EnvironmentMap`). Only the 8 non-specular `ShaderIndex` values are reachable
        /// (`specularEnabled` stays `D9-81`'s still-open gap, same category as `BasicEffect`'s
        /// `PreferPerPixelLighting`). Uses the existing stride-32 layout (`VSInputNmTx` matches it
        /// exactly, unlike `DualTextureEffect`'s case). Defined in `D3D9EffectDraw.cpp`.
        void DrawEnvironmentMapEffectEXT(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                                         std::size_t stride, const Matrix& world, const Matrix& view,
                                         const Matrix& projection, PrimitiveType primitive, int primitiveCount,
                                         const GpuDrawParams& params);
        /// D9-82f: real `SkinnedEffect` dispatch -- per-vertex bone-matrix-array upload
        /// (`Bones[72]`, 216 registers). Only the 12 non-pixel-lighting `ShaderIndex` values are
        /// reachable (`PreferPerPixelLighting` stays `D9-81`'s still-open gap, same as
        /// `BasicEffect`'s case). Uses the existing stride-52 layout (`VSInputNmTxWeights` matches
        /// it exactly). Defined in `D3D9EffectDraw.cpp`.
        void DrawSkinnedEffectEXT(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                                  std::size_t stride, const Matrix& world, const Matrix& view,
                                  const Matrix& projection, PrimitiveType primitive, int primitiveCount,
                                  const GpuDrawParams& params);
        /// D3D9 PBR porting task: real DrawPrimitivesEx dispatch for CNA's own CNAEXT PbrEffect/
        /// SkinnedPbrEffect (`params.pbr`) -- highest-priority branch in `DrawPrimitivesExImpl`'s
        /// own flag cascade (mirrors `EasyGLRenderer::SelectProgram()`'s identical
        /// pbr-before-everything-else priority). Selects the "Pbr3D" shader (stride 48, unskinned)
        /// or "PbrSkinned3D" shader (stride 68, `params.skinned`) -- CNA's own custom vs_3_0/ps_3_0
        /// shaders, not a Microsoft Stock Effect (XNA 4.0 has no PBR effect at all). Defined in
        /// `D3D9PbrDraw.cpp`.
        void DrawPbrEffectEXT(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                              std::size_t stride, const Matrix& world, const Matrix& view,
                              const Matrix& projection, PrimitiveType primitive, int primitiveCount,
                              const GpuDrawParams& params);
        /// D3D9 skinned-vertex-color porting task: real DrawPrimitivesEx dispatch for CNA's own
        /// CNAEXT "SkinnedVertexColor3D" shader (stride 56 -- `SkinnedEffect` plus a vertex `Color`
        /// real XNA's own compiled `SkinnedEffect.fx` bytecode never carries). Selected ahead of
        /// the real `SkinnedEffect` dispatch (`DrawSkinnedEffectEXT`) when `params.skinned` and the
        /// bound vertex buffer's stride is 56. Defined in `D3D9SkinnedVertexColorDraw.cpp`.
        void DrawSkinnedVertexColorEXT(const IVertexBufferRenderer& vb, const IIndexBufferRenderer* ib,
                                       const Matrix& world, const Matrix& view, const Matrix& projection,
                                       PrimitiveType primitive, int primitiveCount,
                                       const GpuDrawParams& params);
        /// CNAEXT: returns (creating on first request) a 1x1 flat tangent-space-normal texture
        /// (RGBA 128,128,255,255 -- decodes in-shader to (0,0,1), the geometric normal
        /// unperturbed) used as PbrEffect's own NormalMap fallback when
        /// `GpuDrawParams::pbrNormalMap` is null, mirroring
        /// `EasyGLRenderer::EnsureDefaultFlatNormalTexture()`'s identical fallback
        /// value/reasoning. Built via the existing public `CreateTexture(ImageData)` path (not a
        /// hand-rolled `LockRect`) so the RGBA8-native byte order every other CNA texture already
        /// relies on is guaranteed correct here too. Defined in `D3D9PbrDraw.cpp`.
        ITextureRenderer* GetOrCreateDefaultFlatNormalTextureEXT();
        /// CNAEXT: returns (creating on first request) a 1x1 opaque white texture, used as the
        /// "map absent" fallback for every other optional PBR map
        /// (`MetallicRoughnessMap`/`EmissiveMap`/`OcclusionMap`) -- (1,1,1,1) is the correct
        /// neutral value for all three (factor*1=factor, tint*1=tint, occlusion 1=unoccluded),
        /// mirroring `EasyGLRenderer::EnsureDefaultWhiteTexture()`. Defined in
        /// `D3D9PbrDraw.cpp`.
        ITextureRenderer* GetOrCreateDefaultWhiteTextureEXT();
        /**
         * @brief A classic stock effect's texture, or XNA's 1x1 opaque black when it has none.
         *
         * graphics shared cleanup GSC-0004: Microsoft XNA reads an unbound classic stock-effect
         * texture as (0,0,0,255). Binding that explicitly keeps the answer independent of what a
         * D3D9 implementation returns for an empty sampler. Defined in `D3D9EffectDraw.cpp`.
         *
         * @param texture The effect's texture, which may be null.
         * @return @p texture, or the lazily created opaque-black texture.
         */
        const ITextureRenderer* ClassicTextureOrBlackEXT(const ITextureRenderer* texture);
        /**
         * @brief EnvironmentMapEffect's cube, or a 1x1 opaque-black cube when it has none.
         *
         * @param cube The effect's environment map, which may be null.
         * @return @p cube, or the lazily created opaque-black cube.
         */
        const ITextureCubeRenderer* ClassicCubeOrBlackEXT(const ITextureCubeRenderer* cube);

        PlatformRendererSurfaceState surface_;
        HWND hwnd_ = nullptr;
        int width_ = 0;
        int height_ = 0;
        int virtualWidth_ = 0;
        int virtualHeight_ = 0;
        int presentationMode_ = 0;

        // D9-30: the actual requested presentation parameters, tracked so D9-33 (resize) and D9-34
        // (device-lost recovery) can rebuild an identical D3DPRESENT_PARAMETERS via
        // BuildPresentParameters() without needing the original GraphicsRendererCreateArgs again.
        int backBufferFormatOrdinal_ = 0;   // Microsoft::Xna::Framework::Graphics::SurfaceFormat::Color
        int depthStencilFormatOrdinal_ = 0; // Microsoft::Xna::Framework::Graphics::DepthFormat::None
        /// D9-128: format of the currently bound depth-stencil surface. Offscreen targets can
        /// differ from the presentation format, and native clear flags must follow this value.
        int activeDepthStencilFormatOrdinal_ = 0;
        /// The depth/stencil tests XNA asked for. They reach D3DRS_ZENABLE/D3DRS_STENCILENABLE only
        /// while the bound target has a depth-stencil surface (DepthFormat::None disables both).
        bool requestedDepthEnable_ = true;
        bool requestedDepthWriteEnable_ = true;
        bool requestedStencilEnable_ = false;
        void PushDepthStencilEnablesEXT(const char* context);
        bool isFullScreen_ = false;
        // A requested exclusive D3D9 reset may be unavailable on a nested/virtual display even
        // though the platform window successfully entered its own fullscreen fallback. Retain the
        // usable windowed swap-chain choice until the fullscreen request changes.
        bool fullscreenUsesWindowedSwapChain_ = false;
        int swapInterval_ = 1;
        /// D9-32: the game's requested Microsoft::Xna::Framework::Graphics::GraphicsProfile
        /// ordinal (Reach=0, HiDef=1), checked against the real device's D3DCAPS9 at construction.
        int graphicsProfileOrdinal_ = 0;
        /// Set by UpdatePresentationFormatEXT() when the tracked format/fullscreen fields
        /// genuinely changed -- tells EnsureDeviceSize() to Reset() even if the window's pixel
        /// size did not also change (a format-only change would otherwise never be noticed).
        bool presentationDirty_ = false;

        // CNAEXT (D9-34): forwards a real device-lost/reset event to GraphicsDevice's own public
        // XNA events. May be empty (default-constructed std::function) if the caller (a direct
        // spike/test, not GraphicsDevice) never set one -- call sites must check before invoking.
        std::function<void(RendererDeviceEvent)> deviceEventCallback_;
        /// D9-34: true from the moment Present() (or DebugSimulateContextLoss()) first detects/
        /// simulates a lost device, until PerformResetRecovery() completes successfully.
        bool deviceLost_ = false;
        /** @brief Keeps an injected loss unavailable until DebugRestoreContext is called. */
        bool simulatedDeviceLoss_ = false;
        /// Per-category safety bits, not a cache of requested XNA state.  D3D9
        /// still sends every native state call; these bits only prevent a caught native failure
        /// from being followed by a draw/clear before the relevant complete application succeeds.
        unsigned int unsafeRenderStateMask_ = 0;
        /// Whether BeginScene() has succeeded without its EndScene() yet.
        mutable bool sceneOpen_ = false;
        struct NativeFailureInjectionEXT
        {
            bool active = false;
            D3D9NativeOperationEXT operation = D3D9NativeOperationEXT::SetRenderState;
            HRESULT result = D3D_OK;
        } nativeFailureInjection_;
        std::array<std::uint64_t, static_cast<std::size_t>(D3D9NativeOperationEXT::Count)>
            nativeCallCounts_{};
        /// D9-40: every live D3DPOOL_DEFAULT resource (dynamic vertex/index buffers so far),
        /// raw/non-owning -- see RegisterDefaultPoolResourceEXT()'s own doc comment.
        std::vector<ID3D9DefaultPoolResourceEXT*> defaultPoolResources_;

        ComPtr<IDirect3D9> d3d9_;
        ComPtr<IDirect3DDevice9> device_;
#if defined(CNA_DIRECTX9_COMPILED_EFFECTS)
        std::shared_ptr<D3D9MojoShaderContextEXT> mojoShaderContext_;
#endif
        D3DCAPS9 caps_{};
        /// D9-53: the device's own implicit default depth-stencil surface, cached by
        /// CacheDefaultDepthStencilSurfaceEXT() so RestoreBackBufferRenderTargetEXT() can restore it
        /// after a custom render target's depth-stencil surface was bound in its place. Null when no
        /// depth format was requested.
        ComPtr<IDirect3DSurface9> defaultDepthStencilSurface_;

        /// D9-53: the currently-bound custom 2D render target, or null when the back buffer is
        /// active. Raw, non-owning -- lifetime is owned by whoever holds the IRenderTargetRenderer.
        /// A multiple-render-target set is tracked in mrtTargets_/mrtCubes_ instead.
        D3D9RenderTargetRenderer* currentCustomRT_ = nullptr;
        /// D9-53: the currently-bound custom cube-map render target face, or null when none is
        /// bound. Separate from currentCustomRT_ (a cube target is a distinct type from a 2D one) --
        /// see SetRenderTargetCubeFace()'s own doc comment for why this field exists at all.
        D3D9RenderTargetCubeRenderer* currentCustomCubeRT_ = nullptr;
        /// E01: every member of the bound multiple-render-target set (slot 0 included), so the
        /// next transition resolves each one -- a multisampled 2D target's resolve and every
        /// member's mip regeneration -- as it does for a single bound target. Empty otherwise.
        std::vector<D3D9RenderTargetRenderer*> mrtTargets_;
        std::vector<D3D9RenderTargetCubeRenderer*> mrtCubes_;
        /// Finishes every bound target (single or set) before a render-target transition.
        void ResolveBoundTargetsEXT();

        /// D9-82: lazily-constructed real vertex/pixel shader object cache (D9-74's
        /// D3D9ShaderCache), keyed by name -- shared across every draw call. Shader objects are not
        /// D3DPOOL_DEFAULT resources (unlike vertex/index buffers) so they survive Reset()
        /// unaffected -- no RegisterDefaultPoolResourceEXT() wiring needed.
        std::unique_ptr<D3D9ShaderCache> shaderCache_;
        /// D9-82: real IDirect3DVertexDeclaration9 objects, cached by vertex stride in bytes. See
        /// GetOrCreateVertexDeclarationEXT().
        std::unordered_map<std::size_t, ComPtr<IDirect3DVertexDeclaration9>> vertexDeclCache_;
        std::map<std::vector<std::uint64_t>, ComPtr<IDirect3DVertexDeclaration9>> streamDeclCache_;
        /// D9-83: CNA's own CNAEXT Instanced3D shader pair + 2-stream vertex declaration, lazily
        /// created on first DrawInstancedPrimitivesEx() call. Not D3DPOOL_DEFAULT resources --
        /// survive Reset() unaffected, same as shaderCache_/vertexDeclCache_ above.
        ComPtr<IDirect3DVertexShader9> instancedVS_;
        ComPtr<IDirect3DPixelShader9> instancedPS_;

        /// CNAEXT BasicEffect/SkinnedEffect point/spot-light variants. The VS input shapes preserve
        /// the optional texture-coordinate/vertex-colour and skinning contracts; textured and
        /// untextured PS twins avoid sampling an unbound texture. Lazily created and reset-independent.
        ComPtr<IDirect3DVertexShader9> basicPunctualVS_;
        ComPtr<IDirect3DVertexShader9> basicPunctualColorVS_;
        ComPtr<IDirect3DVertexShader9> basicPunctualTextureVS_;
        ComPtr<IDirect3DVertexShader9> basicPunctualTextureColorVS_;
        ComPtr<IDirect3DVertexShader9> basicPunctualSkinnedVS_;
        ComPtr<IDirect3DVertexShader9> basicPunctualSkinnedColorVS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualPS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualTexturePS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualPointShadowPS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualSpotOnlyShadowPS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualSpotDirectionalShadowPS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualTexturePointShadowPS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualTextureSpotOnlyShadowPS_;
        ComPtr<IDirect3DPixelShader9> basicPunctualTextureSpotDirectionalShadowPS_;

        /// D3D9 PBR porting task: CNA's own CNAEXT Pbr3D/PbrSkinned3D shader pairs, lazily created
        /// on first `DrawPbrEffectEXT()` call. Not `D3DPOOL_DEFAULT` resources -- survive `Reset()`
        /// unaffected, same as `shaderCache_`/`instancedVS_` above.
        ComPtr<IDirect3DVertexShader9> pbrVS_;
        /// GLTF-465: the stride-60 twin, whose input struct declares COLOR0.
        ComPtr<IDirect3DVertexShader9> pbrColorVS_;
        ComPtr<IDirect3DPixelShader9> pbrPS_;
        ComPtr<IDirect3DPixelShader9> pbrPointShadowPS_;
        ComPtr<IDirect3DPixelShader9> pbrSpotOnlyShadowPS_;
        ComPtr<IDirect3DPixelShader9> pbrSpotDirectionalShadowPS_;
        ComPtr<IDirect3DVertexShader9> pbrSkinnedVS_;
        /// GLTF-465: the stride-80 twin.
        ComPtr<IDirect3DVertexShader9> pbrSkinnedColorVS_;
        ComPtr<IDirect3DPixelShader9> pbrSkinnedPS_;
        ComPtr<IDirect3DPixelShader9> pbrSkinnedPointShadowPS_;
        ComPtr<IDirect3DPixelShader9> pbrSkinnedSpotOnlyShadowPS_;
        ComPtr<IDirect3DPixelShader9> pbrSkinnedSpotDirectionalShadowPS_;
        /// D3D9 skinned-vertex-color porting task: CNA's own CNAEXT SkinnedVertexColor3D shader
        /// pair, lazily created on first `DrawSkinnedVertexColorEXT()` call.
        ComPtr<IDirect3DVertexShader9> skinnedVertexColorVS_;
        ComPtr<IDirect3DPixelShader9> skinnedVertexColorPS_;
        /// CNAEXT: 1x1 fallback textures for PbrEffect's optional maps when unbound. `D3DPOOL_MANAGED`
        /// (via the normal `CreateTexture()` path) -- survive `Reset()` unaffected like every other
        /// CNA D3D9 texture. Lazily created by `GetOrCreateDefault{FlatNormal,White}TextureEXT()`.
        std::unique_ptr<ITextureRenderer> defaultFlatNormalTexture_;
        std::unique_ptr<ITextureRenderer> defaultWhiteTexture_;
        /// The classic stock effects' unbound-slot fallbacks (GSC-0004), created on first use.
        std::unique_ptr<ITextureRenderer> classicNullTexture_;
        std::unique_ptr<ITextureCubeRenderer> classicNullCube_;
    };
}
