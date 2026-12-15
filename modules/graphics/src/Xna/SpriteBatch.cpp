// SPDX-License-Identifier: MS-PL
#include "Microsoft/Xna/Framework/Graphics/SpriteBatch.hpp"
#include "CNA/Diagnostics/Instrumentation.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <stdexcept>

#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "CNA/Internal/Graphics/BuiltInVertexStreams.hpp"
#include "Microsoft/Xna/Framework/Graphics/Effect.hpp"
#include "Microsoft/Xna/Framework/Graphics/IEffectMatrices.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectPass.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectPassCollection.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectTechnique.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexPositionColorTexture.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteFont.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/DepthStencilState.hpp"
#include "Microsoft/Xna/Framework/Graphics/RasterizerState.hpp"
#include "CNA/Internal/Renderers/Common/IGraphicsRenderer.hpp"
#include "Microsoft/Xna/Framework/Graphics/ColorMatrixEffect.hpp"
#include "System/NotSupportedException.hpp"
#include "CNA/Internal/Renderers/Common/XnaStateConversion.hpp"
#include "CNA/Internal/Utf8Decode.hpp"
#include <utility>
#include "System/ArgumentException.hpp"
#include "System/InvalidOperationException.hpp"
#include "System/NotSupportedException.hpp"
#include "System/ObjectDisposedException.hpp"

namespace Microsoft::Xna::Framework::Graphics
{
    using namespace CNA::Internal::Renderers;

    namespace
    {
        // XNA delegates to .NET Framework 4's unstable Array.Sort<T> quicksort. Its depth
        // comparer also treats NaN as equal to every value, so a standard C++ sort would have
        // undefined behavior; reproducing the original partition loop keeps both cases defined.
        template <typename T, typename Compare>
        void XnaArraySort(std::vector<T>& items, Compare compare)
        {
            if (items.size() < 2)
            {
                return;
            }

            const auto swapIfGreater = [&](std::ptrdiff_t first, std::ptrdiff_t second)
            {
                if (first != second && compare(items[static_cast<std::size_t>(first)],
                                               items[static_cast<std::size_t>(second)]) > 0)
                {
                    std::swap(items[static_cast<std::size_t>(first)],
                              items[static_cast<std::size_t>(second)]);
                }
            };

            const auto quickSort = [&](auto&& self, std::ptrdiff_t left, std::ptrdiff_t right) -> void
            {
                do
                {
                    std::ptrdiff_t first = left;
                    std::ptrdiff_t last = right;
                    const std::ptrdiff_t middle = first + ((last - first) >> 1);

                    swapIfGreater(first, middle);
                    swapIfGreater(first, last);
                    swapIfGreater(middle, last);

                    const T pivot = items[static_cast<std::size_t>(middle)];
                    do
                    {
                        while (compare(items[static_cast<std::size_t>(first)], pivot) < 0)
                        {
                            ++first;
                        }
                        while (compare(pivot, items[static_cast<std::size_t>(last)]) < 0)
                        {
                            --last;
                        }
                        if (first > last)
                        {
                            break;
                        }
                        if (first < last)
                        {
                            std::swap(items[static_cast<std::size_t>(first)],
                                      items[static_cast<std::size_t>(last)]);
                        }
                        ++first;
                        --last;
                    }
                    while (first <= last);

                    if (last - left <= right - first)
                    {
                        if (left < last)
                        {
                            self(self, left, last);
                        }
                        left = first;
                    }
                    else
                    {
                        if (first < right)
                        {
                            self(self, first, right);
                        }
                        right = last;
                    }
                }
                while (left < right);
            };

            quickSort(quickSort, 0, static_cast<std::ptrdiff_t>(items.size() - 1));
        }

        [[nodiscard]] int CompareXnaDepth(float first, float second,
                                          bool frontToBack) noexcept
        {
            if (first > second)
            {
                return frontToBack ? 1 : -1;
            }
            if (first < second)
            {
                return frontToBack ? -1 : 1;
            }
            return 0;
        }
    }

    // -----------------------------------------------------------------------
    // Construction
    // -----------------------------------------------------------------------

    SpriteBatch::SpriteBatch(GraphicsDevice& graphicsDevice)
        : GraphicsResource(nullptr)
        , renderer_(graphicsDevice.GetRenderer().CreateSpriteBatch())
    {
        // Refresh SpriteBatch::.ctor IL_0021/0039-003b assigns the parent without
        // AddTrackedObject: only its internal Effect/buffers are device-tracked. Use the
        // unregistered identity path (also used by states) to retain the parent lifetime token
        // without ResourceCreated/ResourceDestroyed or device-driven managed disposal.
        BindSharedResourceIdentityToDevice(&graphicsDevice);
    }

    SpriteBatch::SpriteBatch() = default;

    SpriteBatch::SpriteBatch(std::unique_ptr<ISpriteBatchRenderer> renderer)
        : GraphicsResource(nullptr)
        , renderer_(std::move(renderer))
    {
    }

    SpriteBatch::~SpriteBatch() = default;

    GetTypeNameCPP(SpriteBatch, "Microsoft.Xna.Framework.Graphics.SpriteBatch")

    void SpriteBatch::ReleaseNativeResourcesForDeviceTeardown()
    {
        // Refresh SpriteBatch::.ctor IL_0021/0039-003b leaves the batch untracked, but
        // its Effect and AllocateBuffers' DynamicVertexBuffer/IndexBuffer are tracked children.
        // Release their renderer equivalents while the owner and its context still exist.
        renderer_.reset();
        for (SpriteInfo& sprite : spriteQueue_)
            sprite.texture.reset();
    }

    void SpriteBatch::Dispose(bool disposing)
    {
        if (!isDisposed_)
        {
            renderer_.reset();
            // Disposal releases native storage, not the XNA Begin/End pair or its queue.
            // An already-open Immediate batch can still End and release device accounting.
        }
        GraphicsResource::Dispose(disposing);
    }

    void SpriteBatch::applyRenderState()
    {
        System::ObjectDisposedException::ThrowIf(
            graphicsDevice_ != nullptr && graphicsDeviceLifetime_.expired(), "GraphicsDevice");
        if (graphicsDevice_ != nullptr)
        {
            graphicsDevice_->setBlendStateProperty(blendState_);
            graphicsDevice_->getSamplerStatesProperty()[0] = samplerState_;
            graphicsDevice_->setDepthStencilStateProperty(depthStencilState_);
            graphicsDevice_->setRasterizerStateProperty(rasterizerState_);
        }

        // XNA reaches its destroyed SpriteEffect here (and can fault in native code).
        // Refuse at that boundary without changing the managed Begin/End bookkeeping.
        System::ObjectDisposedException::ThrowIf(getIsDisposedProperty(), "SpriteEffect");

        // A deferred batch retains the caller's state object until this flush boundary. Its
        // properties are still mutable between Begin and End, so refresh the renderer's private
        // SpriteBatch sampler channel from the retained payload immediately before drawing.
        if (renderer_ != nullptr)
        {
            if (graphicsDevice_ != nullptr)
            {
                const auto& viewport = graphicsDevice_->getViewportProperty();
                renderer_->SetViewportSizeEXT(viewport.getWidthProperty(),
                                               viewport.getHeightProperty());
            }
            renderer_->SetSamplerState(
                CNA::Internal::Renderers::NormalizeXnaTextureFilterOrdinal(
                    static_cast<int>(samplerState_.getFilterProperty())),
                CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                    static_cast<int>(samplerState_.getAddressUProperty())),
                CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                    static_cast<int>(samplerState_.getAddressVProperty())),
                CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                    static_cast<int>(samplerState_.getAddressWProperty())),
                samplerState_.getMaxAnisotropyProperty(),
                samplerState_.getMaxMipLevelProperty(),
                samplerState_.getMipMapLevelOfDetailBiasProperty());
        }
        if (graphicsDevice_ != nullptr)
        {
            graphicsDevice_->applySamplerStatesToRenderer(1);
        }
    }

    // -----------------------------------------------------------------------
    // Begin / End
    // -----------------------------------------------------------------------

    void SpriteBatch::Begin()
    {
        Begin(SpriteSortMode::Deferred, static_cast<const BlendState*>(nullptr), nullptr,
              nullptr, nullptr, nullptr, Matrix::getIdentityProperty());
    }

    void SpriteBatch::Begin(SpriteSortMode sprite_sort_mode, const BlendState& blend_state)
    {
        Begin(sprite_sort_mode, blend_state, nullptr, nullptr, nullptr, nullptr,
              Matrix::getIdentityProperty());
    }

    void SpriteBatch::Begin(SpriteSortMode sortMode,
                            const BlendState& blendState,
                            const SamplerState* samplerState,
                            const DepthStencilState* depthStencilState,
                            const RasterizerState* rasterizerState)
    {
        Begin(sortMode, blendState, samplerState, depthStencilState, rasterizerState,
              nullptr, Matrix::getIdentityProperty());
    }

    void SpriteBatch::Begin(SpriteSortMode sortMode,
                            const BlendState* blendState,
                            const SamplerState* samplerState,
                            const DepthStencilState* depthStencilState,
                            const RasterizerState* rasterizerState)
    {
        Begin(sortMode, blendState, samplerState, depthStencilState, rasterizerState,
              nullptr, Matrix::getIdentityProperty());
    }

    void SpriteBatch::Begin(SpriteSortMode sortMode,
                            const BlendState& blendState,
                            const SamplerState* samplerState,
                            const DepthStencilState* depthStencilState,
                            const RasterizerState* rasterizerState,
                            Effect* effect)
    {
        Begin(sortMode, blendState, samplerState, depthStencilState, rasterizerState,
              effect, Matrix::getIdentityProperty());
    }

    void SpriteBatch::Begin(SpriteSortMode sortMode,
                            const BlendState* blendState,
                            const SamplerState* samplerState,
                            const DepthStencilState* depthStencilState,
                            const RasterizerState* rasterizerState,
                            Effect* effect)
    {
        Begin(sortMode, blendState, samplerState, depthStencilState, rasterizerState,
              effect, Matrix::getIdentityProperty());
    }

    void SpriteBatch::Begin(SpriteSortMode sortMode,
                            const BlendState& blendState,
                            const SamplerState* samplerState,
                            const DepthStencilState* depthStencilState,
                            const RasterizerState* rasterizerState,
                            Effect* effect,
                            Matrix transformMatrix)
    {
        Begin(sortMode, &blendState, samplerState, depthStencilState, rasterizerState,
              effect, transformMatrix);
    }

    void SpriteBatch::Begin(SpriteSortMode sortMode,
                            const BlendState* blendState,
                            const SamplerState* samplerState,
                            const DepthStencilState* depthStencilState,
                            const RasterizerState* rasterizerState,
                            Effect* effect,
                            Matrix transformMatrix)
    {
        // XNA Refresh Begin IL_0008-0012: FrameworkResources.EndMustBeCalledBeforeBegin.
        if (begun)
            throw System::InvalidOperationException("Begin cannot be called again until End has been successfully called.");
        // Refresh Begin IL_0081-00b5 permits deferred Begin on a disposed device. Immediate
        // Begin (IL_0065-0066) and deferred End (IL_001c-001d) enter SetRenderState; its
        // viewport read IL_00b8-00be checks the native device (get_Viewport IL_0000-0012).
        // Only a destroyed C++ parent must be refused here, before reading its counters.
        System::ObjectDisposedException::ThrowIf(
            graphicsDevice_ != nullptr && graphicsDeviceLifetime_.expired(), "GraphicsDevice");
        // ColorMatrixEffect is a fixed CPU transform only some renderers apply; elsewhere the
        // sprites would be drawn untransformed without a word (CNA-DEMOS-ISSUE-007).
        if (effect != nullptr && graphicsDevice_ != nullptr &&
            dynamic_cast<const ColorMatrixEffect*>(effect) != nullptr &&
            !graphicsDevice_->GetRenderer().SupportsColorMatrixSpriteEffectEXT())
        {
            throw System::NotSupportedException(
                "SpriteBatch::Begin: this graphics renderer does not apply a ColorMatrixEffect; "
                "use a ShaderEffect instead.");
        }

        blendState_ = blendState ? *blendState : BlendState::AlphaBlend;
        samplerState_ = samplerState ? *samplerState : SamplerState::LinearClamp;
        depthStencilState_ = depthStencilState ? *depthStencilState : DepthStencilState::None;
        rasterizerState_ =
            rasterizerState ? *rasterizerState : RasterizerState::CullCounterClockwise;
        customEffect_ = effect;
        // XNA applies a custom effect's pass after its own SpriteEffect's, so a stock effect's vertex
        // shader replaces the sprite projection: World*View*Projection place each sprite at
        // (x, y, layerDepth) and the transform matrix goes unused. That is how XNA 4.0 draws
        // sprites in a 3D world (3D text, DPSF's billboard particles).
        stockEffect_ = graphicsDevice_ != nullptr && effect != nullptr && effect->IsStockEffectEXT();
        transformMatrix_ = transformMatrix;
        sortMode_ = sortMode;
        spriteQueue_.clear();

        // Microsoft XNA coordinates every SpriteBatch attached to one GraphicsDevice. Multiple
        // deferred batches may coexist, but Immediate is mutually exclusive with all of them.
        // These checks precede Immediate state application and do not publish a failed Begin.
        if (graphicsDevice_ != nullptr)
        {
            if (sortMode_ == SpriteSortMode::Immediate)
            {
                if (graphicsDevice_->spriteBeginCount_ > 0)
                {
                    throw System::InvalidOperationException(
                        "Nesting more than one SpriteBatch.Begin when using a SpriteBatch with SpriteSortMode.Immediate is not allowed.");
                }
            }
            else if (graphicsDevice_->spriteImmediateBeginCount_ > 0)
            {
                throw System::InvalidOperationException(
                    "Nesting more than one SpriteBatch.Begin when using a SpriteBatch with SpriteSortMode.Immediate is not allowed.");
            }
        }

        // Immediate applies state before the pair and device counters become active. Every other
        // sorting mode waits until End(), including an empty batch.
        if (sortMode_ == SpriteSortMode::Immediate)
            applyRenderState();

        if (renderer_)
        {
            try
            {
                if (stockEffect_)
                    graphicsDevice_->GetRenderer().Ensure3DSupported(
                        "SpriteBatch.Begin with a stock effect");
                renderer_->SetCustomEffect(stockEffect_ ? nullptr : customEffect_);
                renderer_->SetTransformMatrix(transformMatrix_);
                // Matches FNA: a null samplerState defaults to SamplerState.LinearClamp, and the
                // resolved state is always (re-)applied — never left over from a previous Begin().
                // ONE call carrying all seven SamplerState properties. The fan-out to the older
                // per-property hooks (SetSamplerAddressW + SetSamplerMipState, which DirectX 9
                // implements) lives in IGraphicsRenderer::SetSamplerState's default body rather
                // than here -- a renderer that overrides the complete hook gets everything
                // directly, one that overrides only the older names keeps being told exactly as
                // before, and this layer does not have to know which family implements which.
                //
                // maxAnisotropy reaches a renderer for the first time here; only sdlgpu's hook
                // ever carried it.
                renderer_->SetSamplerState(
                    CNA::Internal::Renderers::NormalizeXnaTextureFilterOrdinal(
                        static_cast<int>(samplerState_.getFilterProperty())),
                    CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                        static_cast<int>(samplerState_.getAddressUProperty())),
                    CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                        static_cast<int>(samplerState_.getAddressVProperty())),
                    CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                        static_cast<int>(samplerState_.getAddressWProperty())),
                    samplerState_.getMaxAnisotropyProperty(),
                    samplerState_.getMaxMipLevelProperty(),
                    samplerState_.getMipMapLevelOfDetailBiasProperty());
                renderer_->SetImmediateMode(sortMode_ == SpriteSortMode::Immediate);
                renderer_->Begin();
            }
            catch (...)
            {
                // A rejected custom effect used to leave `begun` true even though the renderer never
                // began. Clear the retained front-end state as well, so callers can catch the
                // honest capability exception and begin a valid batch immediately afterwards.
                try { renderer_->SetCustomEffect(nullptr); }
                catch (...) {}
                customEffect_ = nullptr;
                stockEffect_ = false;
                spriteQueue_.clear();
                begun = false;
                throw;
            }
        }
        // Renderer setup can reject an unsupported requested state. Publish a successful Begin
        // and the Microsoft device-level accounting only after that setup completes.
        if (graphicsDevice_ != nullptr)
        {
            if (sortMode_ == SpriteSortMode::Immediate)
                ++graphicsDevice_->spriteImmediateBeginCount_;
            ++graphicsDevice_->spriteBeginCount_;
        }
        begun = true;
    }

    void SpriteBatch::End()
    {
        if (!begun)
            throw System::InvalidOperationException("Begin must be called successfully before End can be called.");
        bool rendererEndAttempted = false;
        const auto releaseDeviceAccounting = [this]()
        {
            if (graphicsDevice_ == nullptr || graphicsDeviceLifetime_.expired())
                return;
            if (sortMode_ == SpriteSortMode::Immediate &&
                graphicsDevice_->spriteImmediateBeginCount_ > 0)
            {
                --graphicsDevice_->spriteImmediateBeginCount_;
            }
            if (graphicsDevice_->spriteBeginCount_ > 0)
                --graphicsDevice_->spriteBeginCount_;
        };
        try
        {
            if (sortMode_ != SpriteSortMode::Immediate)
                applyRenderState();
            if (renderer_)
            {
                if (sortMode_ != SpriteSortMode::Immediate)
                    flushBatch();
                renderer_->FlushPendingSpritesEXT();
                rendererEndAttempted = true;
                renderer_->End();
                renderer_->SetCustomEffect(nullptr);
                // Deferred renderers may submit their final texture group only from End(). Retain
                // every queued texture renderer through that call, then release the queue.
                // The separate public identity distinguishes a destroyed C++ wrapper from an
                // explicitly disposed live wrapper; only the latter is refused by Textures[0].
                spriteQueue_.clear();
            }
            customEffect_ = nullptr;
            stockEffect_ = false;
        }
        catch (...)
        {
            if (renderer_)
                renderer_->DiscardPendingSpritesEXT();
            // Microsoft leaves the Begin/End pair and device counters active when deferred state
            // application or Flush fails. A repeated End retries the same work, and Immediate
            // remains blocked on this device. A CNA-private renderer End failure is different: its
            // backend pair cannot safely be retried, so retain the established recoverable seam.
            if (!rendererEndAttempted)
                throw;

            spriteQueue_.clear();
            if (renderer_)
            {
                try { renderer_->SetCustomEffect(nullptr); }
                catch (...) {}
            }
            customEffect_ = nullptr;
            stockEffect_ = false;
            begun = false;
            releaseDeviceAccounting();
            throw;
        }
        begun = false;
        releaseDeviceAccounting();
    }

    // -----------------------------------------------------------------------
    // Internal helpers
    // -----------------------------------------------------------------------

    void SpriteBatch::pushSprite(const Texture2D& texture,
                                 const Rectangle& dest, const Rectangle& src,
                                 Color color, float rotation, Vector2 origin,
                                 SpriteEffects effects, float layerDepth)
    {
        pushSprite(texture,
                   static_cast<float>(dest.X), static_cast<float>(dest.Y),
                   static_cast<float>(dest.Width), static_cast<float>(dest.Height),
                   src, color, rotation, origin, effects, layerDepth);
    }

    void SpriteBatch::pushSprite(const Texture2D& texture,
                                 float destX, float destY, float destWidth, float destHeight,
                                 const Rectangle& src,
                                 Color color, float rotation, Vector2 origin,
                                 SpriteEffects effects, float layerDepth)
    {
        System::ObjectDisposedException::ThrowIf(
            graphicsDevice_ != nullptr && graphicsDeviceLifetime_.expired(), "GraphicsDevice");
        // Task 717 finding: without this guard, a fully-disposed Texture2D (its last shared_ptr
        // reference released, renderer_ now null) reaching flushSingle/flushBatch would dereference
        // a null ITextureRenderer& via GetRenderer() -- a guaranteed crash, not a graceful failure.
        // FNA itself doesn't guard SpriteBatch.Draw's texture argument, but its managed runtime
        // fails more safely there than a raw C++ null-reference dereference would here, so this is
        // a genuine hardening fix, not just an FNA-parity gap.
        const bool deviceDisposed = graphicsDevice_ != nullptr &&
            graphicsDevice_->getIsDisposedProperty();
        // Refresh InternalDraw IL_01d0-0232 queues Deferred sprites without checking native
        // storage; Immediate RenderBatch reaches TextureCollection.set_Item IL_0000-001a,
        // which checks the disposed device before the texture. No native handle is needed for
        // a queue whose End will fail in SetRenderState.
        System::ObjectDisposedException::ThrowIf(
            deviceDisposed && sortMode_ == SpriteSortMode::Immediate, "GraphicsDevice");
        std::shared_ptr<ITextureRenderer> textureRenderer;
        if (!deviceDisposed)
        {
            System::ObjectDisposedException::ThrowIf(texture.getIsDisposedProperty(),
                                                      texture.getNameProperty());
            textureRenderer = texture.GetRendererWeak().lock();
            if (!textureRenderer)
                throw System::ObjectDisposedException(texture.getNameProperty());
        }
        // A texture belongs to the GraphicsDevice that created it, and its renderer-side handle
        // usually means nothing to another device's renderer -- on NANOVG it means something
        // WORSE than nothing, because NanoVG image handles are small per-context integers that
        // collide across contexts, so a foreign texture names a valid but different image and
        // draws the wrong picture in silence.
        //
        // Rejected here, at Draw(), rather than left to the renderer seam. A renderer-side refusal
        // reached from flushBatch() would throw out of End(), which leaves `begun` true AND the
        // offending sprite in the queue: the next End() refuses it again and the SpriteBatch is
        // unusable for good. Refusing before the sprite is queued keeps the batch consistent in
        // both sort modes -- Immediate forwards straight through, Deferred never queues it.
        //
        // Both sides must be known before this can mean anything: a Texture2D built through
        // CreateWithRendererForTests has no device, and a SpriteBatch may be constructed without
        // one, so an unknown device is not treated as a mismatch.
        if (!deviceDisposed && graphicsDevice_ != nullptr && texture.getGraphicsDeviceProperty() != nullptr &&
            texture.getGraphicsDeviceProperty() != graphicsDevice_)
        {
            throw System::InvalidOperationException(
                "SpriteBatch.Draw: the texture belongs to a different GraphicsDevice than this "
                "SpriteBatch. A resource may only be drawn by the device that created it.");
        }
        CNA_DIAGNOSTICS_FRAME_COUNTER_ADD("Graphics/SpriteSubmissions", 1);
        SpriteInfo info;
        info.texture    = std::move(textureRenderer);
        if (!texture.spriteIdentity_)
            texture.spriteIdentity_ = std::make_shared<Texture2D*>(const_cast<Texture2D*>(&texture));
        info.binding = CNA::Internal::Graphics::SpriteTextureBinding(
            graphicsDevice_, texture.spriteIdentity_);
        info.destX      = destX;
        info.destY      = destY;
        info.destWidth  = destWidth;
        info.destHeight = destHeight;
        info.srcRect    = src;
        info.color      = color;
        info.rotation   = rotation;
        info.origin     = origin;
        info.effects    = effects;
        info.layerDepth = layerDepth;

        if (sortMode_ == SpriteSortMode::Immediate)
        {
            try
            {
                flushSingle(info);
            }
            catch (...)
            {
                // XNA InternalDraw renders directly and never queues a failed Immediate draw.
                // A renderer may have staged vertices before applying the caller's effect.
                if (renderer_)
                    renderer_->DiscardPendingSpritesEXT();
                throw;
            }
        }
        else
        {
            spriteQueue_.push_back(info);
        }
    }

    void SpriteBatch::flushSingle(const SpriteInfo& s)
    {
        System::ObjectDisposedException::ThrowIf(
            graphicsDevice_ != nullptr &&
                (graphicsDeviceLifetime_.expired() || graphicsDevice_->getIsDisposedProperty()),
            "GraphicsDevice");
        System::ObjectDisposedException::ThrowIf(getIsDisposedProperty(), "DynamicVertexBuffer");
        if (!renderer_ || !s.texture) return;
        if (stockEffect_)
        {
            drawThroughStockEffect(&s, 1);
            return;
        }
        if (graphicsDevice_ != nullptr)
        {
            GpuDrawParams params;
            params.texture0 = s.texture.get();
            // XNA draws every sprite batch through GraphicsDevice.DrawIndexedPrimitives
            // (SpriteBatch.PlatformRenderBatch IL_02eb-02fb), whose VerifyCanDraw IL_0011-003e
            // ends the bound targets' lost state.
            graphicsDevice_->ClearBoundRenderTargetsContentLostInternal();
            graphicsDevice_->validateDrawState(&params);
            if (sortMode_ == SpriteSortMode::Immediate)
            {
                // Immediate draws observe the live device slot, not the state captured by Begin.
                // Keep the renderer's private sprite channel in sync without rebinding the device.
                const SamplerState& sampler = graphicsDevice_->getSamplerStatesProperty()[0];
                renderer_->SetSamplerState(
                    CNA::Internal::Renderers::NormalizeXnaTextureFilterOrdinal(
                        static_cast<int>(sampler.getFilterProperty())),
                    CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                        static_cast<int>(sampler.getAddressUProperty())),
                    CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                        static_cast<int>(sampler.getAddressVProperty())),
                    CNA::Internal::Renderers::NormalizeXnaTextureAddressModeOrdinal(
                        static_cast<int>(sampler.getAddressWProperty())),
                    sampler.getMaxAnisotropyProperty(),
                    sampler.getMaxMipLevelProperty(),
                    sampler.getMipMapLevelOfDetailBiasProperty());
            }
        }
        renderer_->SetTextureBindingEXT(s.binding);
        renderer_->Draw(*s.texture,
                       s.destX, s.destY, s.destWidth, s.destHeight,
                       s.srcRect, s.color,
                       s.rotation, s.origin, s.effects, s.layerDepth);
    }

    void SpriteBatch::flushBatch()
    {
        if (spriteQueue_.empty()) return;

        // Non-Immediate draws observe uploads made before End, even when SetData replaced the
        // renderer to preserve texture value-copy isolation. Resolve before sorting/grouping.
        // Keep the retained renderer when the C++ wrapper has been destroyed before End.
        for (SpriteInfo& sprite : spriteQueue_)
            if (auto current = sprite.binding.ResolveRenderer())
                sprite.texture = std::move(current);

        if (sortMode_ == SpriteSortMode::BackToFront)
        {
            XnaArraySort(spriteQueue_,
                [](const SpriteInfo& a, const SpriteInfo& b) {
                    return CompareXnaDepth(a.layerDepth, b.layerDepth, false);
                });
        }
        else if (sortMode_ == SpriteSortMode::FrontToBack)
        {
            XnaArraySort(spriteQueue_,
                [](const SpriteInfo& a, const SpriteInfo& b) {
                    return CompareXnaDepth(a.layerDepth, b.layerDepth, true);
                });
        }
        else if (sortMode_ == SpriteSortMode::Texture)
        {
            XnaArraySort(spriteQueue_,
                [](const SpriteInfo& a, const SpriteInfo& b) {
                    const auto less = std::less<const ITextureRenderer*>{};
                    if (less(b.texture.get(), a.texture.get())) return -1;
                    if (less(a.texture.get(), b.texture.get())) return 1;
                    return 0;
                });
        }
        else if (sortMode_ != SpriteSortMode::Deferred)
        {
            throw System::NotSupportedException();
        }
        // Deferred: no sort, submission order.

        if (stockEffect_ && renderer_)
        {
            // One draw per run of sprites sharing a texture, at most XNA's 2,048 per draw.
            constexpr std::size_t maxBatchSize = 2048;
            std::size_t start = 0;
            while (start < spriteQueue_.size())
            {
                std::size_t end = start + 1;
                while (end < spriteQueue_.size() && end - start < maxBatchSize &&
                       spriteQueue_[end].texture == spriteQueue_[start].texture &&
                       spriteQueue_[end].binding == spriteQueue_[start].binding)
                    ++end;
                drawThroughStockEffect(&spriteQueue_[start], end - start);
                start = end;
            }
            return;
        }

        for (const SpriteInfo& s : spriteQueue_)
            flushSingle(s);
    }

    void SpriteBatch::drawThroughStockEffect(const SpriteInfo* sprites, const std::size_t count)
    {
        const ITextureRenderer& texture = *sprites[0].texture;
        GpuDrawParams params;
        params.texture0 = &texture;
        // As flushSingle: XNA's per-batch DrawIndexedPrimitives -> VerifyCanDraw IL_0011-003e.
        graphicsDevice_->ClearBoundRenderTargetsContentLostInternal();
        graphicsDevice_->validateDrawState(&params);

        const float textureWidth = static_cast<float>(texture.GetWidth());
        const float textureHeight = static_cast<float>(texture.GetHeight());
        std::vector<VertexPositionColorTexture> vertices;
        std::vector<std::uint16_t> indices;
        vertices.reserve(count * 4);
        indices.reserve(count * 6);
        for (std::size_t i = 0; i < count; ++i)
        {
            const SpriteInfo& s = sprites[i];
            const float sourceWidth = static_cast<float>(s.srcRect.Width);
            const float sourceHeight = static_cast<float>(s.srcRect.Height);
            float u1 = static_cast<float>(s.srcRect.X) / textureWidth;
            float v1 = static_cast<float>(s.srcRect.Y) / textureHeight;
            float u2 = u1 + sourceWidth / textureWidth;
            float v2 = v1 + sourceHeight / textureHeight;
            if ((static_cast<int>(s.effects) & static_cast<int>(SpriteEffects::FlipHorizontally)) != 0)
                std::swap(u1, u2);
            if ((static_cast<int>(s.effects) & static_cast<int>(SpriteEffects::FlipVertically)) != 0)
                std::swap(v1, v2);

            const float scaleX = sourceWidth != 0.0f ? s.destWidth / sourceWidth : 0.0f;
            const float scaleY = sourceHeight != 0.0f ? s.destHeight / sourceHeight : 0.0f;
            const float cosR = std::cos(s.rotation);
            const float sinR = std::sin(s.rotation);
            const auto corner = [&](float cornerX, float cornerY, float u, float v)
            {
                const float px = (cornerX - s.origin.X) * scaleX;
                const float py = (cornerY - s.origin.Y) * scaleY;
                vertices.emplace_back(
                    Vector3(s.destX + px * cosR - py * sinR, s.destY + px * sinR + py * cosR,
                            s.layerDepth),
                    s.color, Vector2(u, v));
            };
            const auto base = static_cast<std::uint16_t>(i * 4);
            corner(0.0f, 0.0f, u1, v1);
            corner(sourceWidth, 0.0f, u2, v1);
            corner(0.0f, sourceHeight, u1, v2);
            corner(sourceWidth, sourceHeight, u2, v2);
            for (const int offset : {0, 1, 2, 1, 3, 2})
                indices.push_back(static_cast<std::uint16_t>(base + offset));
        }

        // Drawn as XNA's own SpriteBatch draws: user-indexed primitives, once per pass, with the
        // sprite texture in unit 0 because XNA assigns Textures[0] after the pass and so overrides
        // the effect's own Texture parameter.
        using CNA::Internal::Graphics::PositionColorTextureStream;
        std::vector<PositionColorTextureStream> packed(vertices.size());
        for (std::size_t i = 0; i < vertices.size(); ++i)
            packed[i] = CNA::Internal::Graphics::Pack(vertices[i]);
        IGraphicsRenderer& device = graphicsDevice_->GetRenderer();
        auto vertexBuffer = device.CreateVertexBuffer(static_cast<int>(packed.size()));
        vertexBuffer->SetVertexDeclaration(VertexPositionColorTexture::getVertexDeclarationStatic());
        vertexBuffer->SetData(packed.data(), static_cast<int>(packed.size()),
                              sizeof(PositionColorTextureStream));
        auto indexBuffer = device.CreateIndexBuffer16(static_cast<int>(indices.size()));
        indexBuffer->SetData16(indices.data(), static_cast<int>(indices.size()));

        EffectPassCollection& passes = customEffect_->getCurrentTechniqueProperty()->getPassesProperty();
        for (int pass = 0; pass < passes.getCountProperty(); ++pass)
        {
            passes[pass]->Apply();
            // XNA SpriteBatch.RenderBatch publishes after Apply, before every draw/pass.
            sprites[0].binding.Apply();
            GpuDrawParams drawParams;
            customEffect_->FillGpuDrawParams(drawParams);
            drawParams.texture0 = &texture;
            // A clone of a stock effect has no World/View/Projection of its own: its stock vertex
            // shader reads the WorldViewProj its Apply captured (HND-TQ-25 D9).
            Matrix world, view, projection;
            if (!customEffect_->GetStockCloneDrawMatricesInternal(world, view, projection))
            {
                const auto& matrices = dynamic_cast<const IEffectMatrices&>(*customEffect_);
                world = matrices.getWorldProperty();
                view = matrices.getViewProperty();
                projection = matrices.getProjectionProperty();
            }
            graphicsDevice_->applySamplerStatesToRenderer();
            device.DrawIndexedPrimitivesEx(
                *vertexBuffer, *indexBuffer, world, view, projection, PrimitiveType::TriangleList,
                static_cast<int>(count * 2), drawParams);
        }
    }

    // -----------------------------------------------------------------------
    // Draw overloads
    // -----------------------------------------------------------------------

    void SpriteBatch::Draw(const Texture2D& texture, float x, float y)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        pushSprite(texture,
                   x, y,
                   static_cast<float>(w), static_cast<float>(h),
                   Rectangle(0, 0, w, h),
                   Color(255, 255, 255, 255),
                   0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f);
    }

    void SpriteBatch::Draw(const Texture2D& texture,
                           const Rectangle& destinationRectangle,
                           const Rectangle& sourceRectangle,
                           Color color)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        pushSprite(texture, destinationRectangle, sourceRectangle,
                   color, 0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f);
    }

    void SpriteBatch::Draw(const Texture2D& texture,
                           const Rectangle& destinationRectangle,
                           const Rectangle& sourceRectangle,
                           Color color,
                           float rotation_rad,
                           Vector2 origin,
                           SpriteEffects effect,
                           float layerDepth)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        pushSprite(texture, destinationRectangle, sourceRectangle,
                   color, rotation_rad, origin, effect, layerDepth);
    }

    // -----------------------------------------------------------------------
    // DrawString overloads
    // -----------------------------------------------------------------------

    // -----------------------------------------------------------------------
    // Draw overloads — position/rectangle + optional source-rectangle variants
    // -----------------------------------------------------------------------

    void SpriteBatch::Draw(const Texture2D& texture, Vector2 position, Color color)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        pushSprite(texture,
                   position.X, position.Y,
                   static_cast<float>(w), static_cast<float>(h),
                   Rectangle(0, 0, w, h),
                   color, 0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f);
    }

    void SpriteBatch::Draw(const Texture2D& texture, Vector2 position,
                           std::optional<Rectangle> sourceRectangle, Color color)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        const Rectangle src = sourceRectangle.has_value() ? sourceRectangle.value() : Rectangle(0, 0, w, h);
        const int dw = sourceRectangle.has_value() ? src.Width  : w;
        const int dh = sourceRectangle.has_value() ? src.Height : h;
        pushSprite(texture,
                   position.X, position.Y,
                   static_cast<float>(dw), static_cast<float>(dh),
                   src, color, 0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f);
    }

    void SpriteBatch::Draw(const Texture2D& texture, Vector2 position,
                           std::optional<Rectangle> sourceRectangle, Color color,
                           float rotation, Vector2 origin, float scale,
                           SpriteEffects effects, float layerDepth)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        const Rectangle src = sourceRectangle.has_value() ? sourceRectangle.value() : Rectangle(0, 0, w, h);
        const int dw = sourceRectangle.has_value() ? src.Width  : w;
        const int dh = sourceRectangle.has_value() ? src.Height : h;
        const float destinationWidth = static_cast<float>(dw) * scale;
        const float destinationHeight = static_cast<float>(dh) * scale;
        pushSprite(texture,
                   position.X, position.Y, destinationWidth, destinationHeight,
                   src, color, rotation, origin, effects, layerDepth);
    }

    void SpriteBatch::Draw(const Texture2D& texture, Vector2 position,
                           std::optional<Rectangle> sourceRectangle, Color color,
                           float rotation, Vector2 origin, Vector2 scale,
                           SpriteEffects effects, float layerDepth)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        const Rectangle src = sourceRectangle.has_value() ? sourceRectangle.value() : Rectangle(0, 0, w, h);
        const int dw = sourceRectangle.has_value() ? src.Width  : w;
        const int dh = sourceRectangle.has_value() ? src.Height : h;
        const float destinationWidth = static_cast<float>(dw) * scale.X;
        const float destinationHeight = static_cast<float>(dh) * scale.Y;
        pushSprite(texture,
                   position.X, position.Y, destinationWidth, destinationHeight,
                   src, color, rotation, origin, effects, layerDepth);
    }

    void SpriteBatch::Draw(const Texture2D& texture,
                           const Rectangle& destinationRectangle, Color color)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        pushSprite(texture, destinationRectangle, Rectangle(0, 0, w, h),
                   color, 0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f);
    }

    void SpriteBatch::Draw(const Texture2D& texture,
                           const Rectangle& destinationRectangle,
                           std::optional<Rectangle> sourceRectangle, Color color)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        const Rectangle src = sourceRectangle.has_value() ? sourceRectangle.value() : Rectangle(0, 0, w, h);
        pushSprite(texture, destinationRectangle, src,
                   color, 0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f);
    }

    void SpriteBatch::Draw(const Texture2D& texture,
                           const Rectangle& destinationRectangle,
                           std::optional<Rectangle> sourceRectangle,
                           Color color,
                           float rotation_rad,
                           Vector2 origin,
                           SpriteEffects effect,
                           float layerDepth)
    {
        if (!begun) throw System::InvalidOperationException("Begin must be called successfully before a Draw can be called.");
        if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
        const int w = texture.getWidthProperty();
        const int h = texture.getHeightProperty();
        const Rectangle src = sourceRectangle.has_value() ? sourceRectangle.value() : Rectangle(0, 0, w, h);
        pushSprite(texture, destinationRectangle, src,
                   color, rotation_rad, origin, effect, layerDepth);
    }

    // -----------------------------------------------------------------------
    // DrawString overloads
    // -----------------------------------------------------------------------

    void SpriteBatch::DrawString(const SpriteFont& spriteFont,
                                 const std::string& text,
                                 Vector2 position,
                                 Color color)
    {
        DrawString(spriteFont, text, position, color, 0.0f, Vector2::getZeroProperty(),
                   Vector2(1.0f, 1.0f), SpriteEffects::None, 0.0f);
    }

    void SpriteBatch::DrawString(const SpriteFont& spriteFont,
                                 const std::string& text,
                                 Vector2 position,
                                 Color color,
                                 float rotation,
                                 Vector2 origin,
                                 float scale,
                                 SpriteEffects effects,
                                 float layerDepth)
    {
        DrawString(spriteFont, text, position, color, rotation, origin,
                   Vector2(scale, scale), effects, layerDepth);
    }

    void SpriteBatch::DrawString(const SpriteFont& spriteFont,
                                 const std::string& text,
                                 Vector2 position,
                                 Color color,
                                 float rotation,
                                 Vector2 origin,
                                 Vector2 scale,
                                 SpriteEffects effects,
                                 float layerDepth)
    {
        if (text.empty()) return;

        const Texture2D& texture = spriteFont.textureValue_;

        // Keep layerDepth in the original Single domain. The sorted modes reproduce XNA's
        // Array.Sort partitioning explicitly, including its unordered NaN comparisons.

        const float sinR = std::sin(rotation);
        const float cosR = std::cos(rotation);

        // Mirrors FNA's SpriteBatch.DrawString axis-direction tables, indexed by (int)effects
        // (None=0, FlipHorizontally=1, FlipVertically=2, FlipHorizontally|FlipVertically=3 --
        // SpriteEffects is a composable [Flags] enum, so the 4th, combined value is real and
        // reachable; these tables were previously sized for 3 entries, an OOB
        // stack read for effIdx=3). When effects != None, the whole string is measured up front
        // and `origin` is shifted by the measured size on the mirrored axis, so the flip pivots
        // around the correct edge of the text block -- otherwise each glyph would individually
        // flip in place without the character SEQUENCE itself mirroring (previously CNA's own
        // bug: effects was forwarded to pushSprite for intra-glyph texture flip only, never
        // affecting glyph placement/order at all).
        static constexpr float axisDirX[4]        = {-1.0f, 1.0f, -1.0f, 1.0f};
        static constexpr float axisDirY[4]        = {-1.0f, -1.0f, 1.0f, 1.0f};
        static constexpr float axisIsMirroredX[4] = { 0.0f, 1.0f,  0.0f, 1.0f};
        static constexpr float axisIsMirroredY[4] = { 0.0f, 0.0f,  1.0f, 1.0f};
        // Matches FNA's own `effects &= (SpriteEffects) 0x03;`: only the two low bits are
        // meaningful, masked defensively before use as a table index.
        effects = effects & static_cast<SpriteEffects>(0x03);
        const int effIdx = static_cast<int>(effects);

        Vector2 baseOffset = origin;
        if (effects != SpriteEffects::None)
        {
            const Vector2 size = spriteFont.MeasureString(text);
            baseOffset.X -= size.X * axisIsMirroredX[effIdx];
            baseOffset.Y -= size.Y * axisIsMirroredY[effIdx];
        }

        Vector2 curOffset(0.0f, 0.0f);
        bool firstInLine = true;

        // One UTF-16 code unit at a time, as XNA's StringProxy walks a .NET string: a supplementary
        // character is its high surrogate, then its low one.
        charcs pendingLowSurrogate = 0;
        for (std::size_t i = 0; i < text.size() || pendingLowSurrogate != 0;)
        {
            const charcs c = pendingLowSurrogate != 0
                ? std::exchange(pendingLowSurrogate, charcs{0})
                : CNA::Internal::DecodeUtf8CodePoint(text, i, &pendingLowSurrogate);

            if (c == u'\r') continue;
            if (c == u'\n')
            {
                curOffset.X = 0.0f;
                curOffset.Y += static_cast<float>(spriteFont.lineSpacing_);
                firstInLine = true;
                continue;
            }

            const int index = spriteFont.getIndexForCharacter(c);

            // XNA 4.0 Refresh SpriteFont.InternalDraw IL_00b6-0132 resolves glyphs before
            // Draw (IL_0270) reaches SpriteBatch.InternalDraw's pair guard (IL_0013-0025).
            // Unlike FNA's eager CheckBegin, empty/control-only text does not need Begin,
            // and an unavailable character fails before the pair guard.
            if (!begun)
                throw System::InvalidOperationException(
                    "Begin must be called successfully before a Draw can be called.");
            if (!renderer_ && !getIsDisposedProperty() && graphicsDevice_ == nullptr) return;
            if (texture.getWidthProperty() == 0) return;

            const Vector3& cKern = spriteFont.kerning_[index];
            if (firstInLine)
            {
                // The first glyph of a line takes only a POSITIVE left side bearing, and
                // no Spacing. Measured against a live XNA 4.0 build (SAMPLE-031): with the
                // sample's 'A' and 'X', whose kerning.X is -1, XNA advances 0 and places the
                // glyph flush at the draw position; with 'B', whose kerning.X is +1, it
                // advances 1. MeasureString returns the same single-character width whether
                // that font's Spacing is 0, 3 or -2, so Spacing is not applied to a line's
                // first glyph either. FNA writes Math.Abs(cKern.X) here, which pushes a
                // negative bearing RIGHT by its magnitude instead of clamping it away.
                curOffset.X += std::max(cKern.X, 0.0f);
                firstInLine = false;
            }
            else
            {
                curOffset.X += spriteFont.spacing_ + cKern.X;
            }

            const Rectangle& cCrop  = spriteFont.croppingData_[index];
            const Rectangle& cGlyph = spriteFont.glyphData_[index];

            float offsetX = baseOffset.X + (curOffset.X + static_cast<float>(cCrop.X)) * axisDirX[effIdx];
            float offsetY = baseOffset.Y + (curOffset.Y + static_cast<float>(cCrop.Y)) * axisDirY[effIdx];
            if (effects != SpriteEffects::None)
            {
                // XNA SpriteFont.InternalDraw IL_01e5-0217 uses crop.X-crop.Width
                // for a horizontal flip. FNA's -crop.X-glyph.Width differs for trimmed glyphs.
                offsetX += (static_cast<float>(cCrop.Width) - 2.0f * static_cast<float>(cCrop.X))
                         * axisIsMirroredX[effIdx];
                offsetY += static_cast<float>(cGlyph.Height) * axisIsMirroredY[effIdx];
            }
            const float localX  = -offsetX;
            const float localY  = -offsetY;
            const float scaledX = localX * scale.X;
            const float scaledY = localY * scale.Y;
            const float rotX    = scaledX * cosR - scaledY * sinR;
            const float rotY    = scaledX * sinR + scaledY * cosR;

            // A glyph's destination stays in floating point, exactly as Draw()'s does. Measured
            // against a live XNA 4.0 build (SAMPLE-031): the sample's own overlay text drawn at
            // (64.5, 64.5) comes out of XNA filtered ACROSS the half pixel -- the row through
            // its 'A' reads 121, 162, 174, 174, 162, 121 where a whole-pixel glyph reads
            // 255, 255, 255, 255 -- and the same is visible at a fractional scale. Quantising
            // here (which is what CNA did until this was measured) snapped every glyph onto a
            // whole pixel and lost that, while Draw() had already been corrected.
            const float destinationX = position.X + rotX;
            const float destinationY = position.Y + rotY;
            const float destinationWidth = static_cast<float>(cGlyph.Width) * scale.X;
            const float destinationHeight = static_cast<float>(cGlyph.Height) * scale.Y;

            pushSprite(texture, destinationX, destinationY, destinationWidth, destinationHeight,
                       cGlyph, color, rotation, Vector2::getZeroProperty(), effects, layerDepth);

            curOffset.X += cKern.Y + cKern.Z;
        }
    }

    void SpriteBatch::DrawString(const SpriteFont& spriteFont,
                                 const System::Text::StringBuilder& text,
                                 Vector2 position, Color color)
    {
        DrawString(spriteFont, text.ToString(), position, color);
    }

    void SpriteBatch::DrawString(const SpriteFont& spriteFont,
                                 const System::Text::StringBuilder& text,
                                 Vector2 position, Color color,
                                 float rotation, Vector2 origin, float scale,
                                 SpriteEffects effects, float layerDepth)
    {
        DrawString(spriteFont, text.ToString(), position, color,
                   rotation, origin, scale, effects, layerDepth);
    }

    void SpriteBatch::DrawString(const SpriteFont& spriteFont,
                                 const System::Text::StringBuilder& text,
                                 Vector2 position, Color color,
                                 float rotation, Vector2 origin, Vector2 scale,
                                 SpriteEffects effects, float layerDepth)
    {
        DrawString(spriteFont, text.ToString(), position, color,
                   rotation, origin, scale, effects, layerDepth);
    }
}
