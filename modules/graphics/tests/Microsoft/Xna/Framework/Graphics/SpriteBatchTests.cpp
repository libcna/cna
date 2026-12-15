// SPDX-License-Identifier: MS-PL

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <optional>

#include "CNA/RendererTestGate.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteBatch.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteSortMode.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteEffects.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteFont.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"
#include "Microsoft/Xna/Framework/Color.hpp"
#include "Microsoft/Xna/Framework/Rectangle.hpp"
#include "Microsoft/Xna/Framework/Vector2.hpp"
#include "System/ArgumentException.hpp"
#include "System/InvalidOperationException.hpp"
#include "System/NotSupportedException.hpp"
#include "System/ObjectDisposedException.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SurfaceFormat.hpp"
#include "Microsoft/Xna/Framework/Graphics/TextureAddressMode.hpp"
#include "Microsoft/Xna/Framework/Graphics/TextureFilter.hpp"

#include "RecordingSpriteBatchRenderer.hpp"

#include <cstddef>
#include <memory>
#include <vector>

using Microsoft::Xna::Framework::Color;
using Microsoft::Xna::Framework::Rectangle;
using Microsoft::Xna::Framework::Vector2;
using Microsoft::Xna::Framework::Graphics::SpriteBatch;
using Microsoft::Xna::Framework::Graphics::SpriteEffects;
using Microsoft::Xna::Framework::Graphics::SpriteFont;
using Microsoft::Xna::Framework::Graphics::SpriteSortMode;
using Microsoft::Xna::Framework::Graphics::Texture2D;
using Microsoft::Xna::Framework::Graphics::BlendState;
using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
using Microsoft::Xna::Framework::Graphics::SamplerState;
using CNA::Internal::Renderers::DummyTextureRenderer;
using CNA::Internal::Renderers::RecordingSpriteBatchRenderer;
using namespace CNA::Testing::Renderers; // NOLINT(google-build-using-namespace)

namespace
{
    class DestructionTrackingSpriteBatchRenderer final : public RecordingSpriteBatchRenderer
    {
    public:
        explicit DestructionTrackingSpriteBatchRenderer(bool& destroyed)
            : destroyed_(destroyed)
        {
        }

        ~DestructionTrackingSpriteBatchRenderer() override
        {
            destroyed_ = true;
        }

    private:
        bool& destroyed_;
    };

    class ThrowOnceEndSpriteBatchRenderer final : public RecordingSpriteBatchRenderer
    {
    public:
        void End() override
        {
            if (!thrown_)
            {
                thrown_ = true;
                throw std::runtime_error("synthetic renderer End failure");
            }
            RecordingSpriteBatchRenderer::End();
        }

    private:
        bool thrown_ = false;
    };

    // Overrides only the per-property sampler hooks -- DirectX 9's shape -- so every value below
    // reaches it through ISpriteBatchRenderer::SetSamplerState's default fan-out.
    class RecordingSamplerSpriteBatchRenderer final : public RecordingSpriteBatchRenderer
    {
    public:
        void SetSamplerFilter(int value) override { filter = value; }
        void SetSamplerMaxAnisotropy(int value) override { maxAnisotropy = value; }
        void SetSamplerMipState(int maxMip, float bias) override
        {
            maxMipLevel = maxMip;
            lodBias = bias;
        }
        void SetSamplerAddressMode(int u, int v) override
        {
            addressU = u;
            addressV = v;
        }
        void SetSamplerAddressW(int w) override { addressW = w; }

        int filter = -1;
        int addressU = -1;
        int addressV = -1;
        int addressW = -1;
        int maxAnisotropy = -1;
        int maxMipLevel = -1;
        float lodBias = 0.0f;
    };

    enum class BlendBeginOverload { SortAndBlend, States, Effect, Transform };

    class SpriteBatchBlendReferenceTest : public testing::TestWithParam<BlendBeginOverload>
    {
    protected:
        void Begin(SpriteBatch& batch, SpriteSortMode mode, const BlendState& blend)
        {
            switch (GetParam())
            {
                case BlendBeginOverload::SortAndBlend:
                    batch.Begin(mode, blend);
                    break;
                case BlendBeginOverload::States:
                    batch.Begin(mode, blend, nullptr, nullptr, nullptr);
                    break;
                case BlendBeginOverload::Effect:
                    batch.Begin(mode, blend, nullptr, nullptr, nullptr, nullptr);
                    break;
                case BlendBeginOverload::Transform:
                    batch.Begin(mode, blend, nullptr, nullptr, nullptr, nullptr,
                                Microsoft::Xna::Framework::Matrix::getIdentityProperty());
                    break;
            }
        }
    };
}

// -----------------------------------------------------------------------
// SpriteSortMode — enum values (XNA 4.0 specifies the underlying integers)
// -----------------------------------------------------------------------

TEST(SpriteSortModeTest, DeferredIsZero)
{
    EXPECT_EQ(static_cast<int>(SpriteSortMode::Deferred), 0);
}

TEST(SpriteSortModeTest, ImmediateIsOne)
{
    EXPECT_EQ(static_cast<int>(SpriteSortMode::Immediate), 1);
}

TEST(SpriteSortModeTest, TextureIsTwo)
{
    EXPECT_EQ(static_cast<int>(SpriteSortMode::Texture), 2);
}

TEST(SpriteSortModeTest, BackToFrontIsThree)
{
    EXPECT_EQ(static_cast<int>(SpriteSortMode::BackToFront), 3);
}

TEST(SpriteSortModeTest, FrontToBackIsFour)
{
    EXPECT_EQ(static_cast<int>(SpriteSortMode::FrontToBack), 4);
}

// -----------------------------------------------------------------------
// SpriteEffects — enum values
// -----------------------------------------------------------------------

TEST(SpriteEffectsTest, NoneIsZero)
{
    EXPECT_EQ(static_cast<int>(SpriteEffects::None), 0);
}

TEST(SpriteEffectsTest, FlipHorizontallyIsOne)
{
    EXPECT_EQ(static_cast<int>(SpriteEffects::FlipHorizontally), 1);
}

TEST(SpriteEffectsTest, FlipVerticallyIsTwo)
{
    EXPECT_EQ(static_cast<int>(SpriteEffects::FlipVertically), 2);
}

TEST(SpriteEffectsTest, FlipHorizontallyAndFlipVerticallyAreDifferent)
{
    EXPECT_NE(SpriteEffects::FlipHorizontally, SpriteEffects::FlipVertically);
}

TEST(SpriteEffectsTest, NoneIsDifferentFromFlipHorizontally)
{
    EXPECT_NE(SpriteEffects::None, SpriteEffects::FlipHorizontally);
}

// -----------------------------------------------------------------------
// SpriteBatch — no-renderer construction and guard throws
//
// A default-constructed SpriteBatch has no renderer and no graphics device.
// Begin/End/Draw overloads that guard on `begun` still fire before any
// renderer or texture access, so these tests do not need a GPU context.
// -----------------------------------------------------------------------

TEST(SpriteBatchTest, DefaultConstructorDoesNotThrow)
{
    EXPECT_NO_THROW(SpriteBatch batch);
}

TEST(SpriteBatchTest, EndWithoutBeginThrows)
{
    SpriteBatch batch;
    EXPECT_THROW(batch.End(), System::InvalidOperationException);
}

TEST(SpriteBatchTest, BeginWithoutRendererDoesNotThrow)
{
    SpriteBatch batch;
    EXPECT_NO_THROW(batch.Begin());
}

TEST(SpriteBatchTest, RepeatedDisposePreservesOpenPair)
{
    SpriteBatch batch;
    batch.Begin();
    EXPECT_NO_THROW(batch.Dispose());
    EXPECT_NO_THROW(batch.Dispose());
    EXPECT_TRUE(batch.getIsDisposedProperty());
    EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
    EXPECT_THROW(batch.End(), System::ObjectDisposedException);
}

TEST(SpriteBatchTest, BeginSortBlendWithoutRendererDoesNotThrow)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    SpriteBatch batch;
    EXPECT_NO_THROW(batch.Begin(SpriteSortMode::Deferred, BlendState::AlphaBlend));
}

TEST(SpriteBatchTest, BeginAcceptsConstPresetStates)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::DepthStencilState;
    using Microsoft::Xna::Framework::Graphics::RasterizerState;
    using Microsoft::Xna::Framework::Graphics::SamplerState;
    SpriteBatch batch;

    EXPECT_NO_THROW(batch.Begin(SpriteSortMode::Deferred,
                                BlendState::AlphaBlend,
                                &SamplerState::LinearWrap,
                                &DepthStencilState::None,
                                &RasterizerState::CullNone));
    batch.End();
}

TEST(SpriteBatchTest, BeginPublishesLinearClampWhenSamplerIsNull)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Graphics::SamplerState;
    GraphicsDevice device;
    device.getSamplerStatesProperty()[0] = SamplerState::PointWrap;
    SpriteBatch batch(device);

    batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend, nullptr, nullptr, nullptr);

    const SamplerState& actual = device.getSamplerStatesProperty()[0];
    EXPECT_EQ(actual.getFilterProperty(), SamplerState::LinearClamp.getFilterProperty());
    EXPECT_EQ(actual.getAddressUProperty(), SamplerState::LinearClamp.getAddressUProperty());
    EXPECT_EQ(actual.getAddressVProperty(), SamplerState::LinearClamp.getAddressVProperty());
    EXPECT_EQ(actual.getAddressWProperty(), SamplerState::LinearClamp.getAddressWProperty());
    EXPECT_EQ(actual.getMaxAnisotropyProperty(),
              SamplerState::LinearClamp.getMaxAnisotropyProperty());
    EXPECT_EQ(actual.getMaxMipLevelProperty(),
              SamplerState::LinearClamp.getMaxMipLevelProperty());
    EXPECT_FLOAT_EQ(actual.getMipMapLevelOfDetailBiasProperty(),
                    SamplerState::LinearClamp.getMipMapLevelOfDetailBiasProperty());
    batch.End();
}

TEST(SpriteBatchTest, BeginPublishesExplicitSamplerStateToDeviceSlotZero)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Graphics::SamplerState;
    using Microsoft::Xna::Framework::Graphics::TextureAddressMode;
    using Microsoft::Xna::Framework::Graphics::TextureFilter;
    GraphicsDevice device;
    SamplerState requested;
    requested.setFilterProperty(TextureFilter::MinLinearMagPointMipLinear);
    requested.setAddressUProperty(TextureAddressMode::Mirror);
    requested.setAddressVProperty(TextureAddressMode::Wrap);
    requested.setAddressWProperty(TextureAddressMode::Clamp);
    requested.setMaxAnisotropyProperty(7);
    requested.setMaxMipLevelProperty(3);
    requested.setMipMapLevelOfDetailBiasProperty(-0.75f);
    SpriteBatch batch(device);

    batch.Begin(SpriteSortMode::Immediate, static_cast<const BlendState*>(nullptr),
                &requested, nullptr, nullptr);

    const SamplerState& actual = device.getSamplerStatesProperty()[0];
    EXPECT_EQ(actual.getFilterProperty(), requested.getFilterProperty());
    EXPECT_EQ(actual.getAddressUProperty(), requested.getAddressUProperty());
    EXPECT_EQ(actual.getAddressVProperty(), requested.getAddressVProperty());
    EXPECT_EQ(actual.getAddressWProperty(), requested.getAddressWProperty());
    EXPECT_EQ(actual.getMaxAnisotropyProperty(), requested.getMaxAnisotropyProperty());
    EXPECT_EQ(actual.getMaxMipLevelProperty(), requested.getMaxMipLevelProperty());
    EXPECT_FLOAT_EQ(actual.getMipMapLevelOfDetailBiasProperty(),
                    requested.getMipMapLevelOfDetailBiasProperty());
    batch.End();
}

TEST(SpriteBatchTest, BeginFiveParameterNullBlendUsesAlphaBlend)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    GraphicsDevice device;
    device.setBlendStateProperty(BlendState::Opaque);
    SpriteBatch batch(device);

    batch.Begin(SpriteSortMode::Deferred, static_cast<const BlendState*>(nullptr),
                nullptr, nullptr, nullptr);
    batch.End();

    EXPECT_EQ(device.getBlendStateProperty().getColorDestinationBlendProperty(),
              BlendState::AlphaBlend.getColorDestinationBlendProperty());
}

TEST(SpriteBatchTest, BeginSixParameterNullBlendUsesAlphaBlend)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    GraphicsDevice device;
    device.setBlendStateProperty(BlendState::Opaque);
    SpriteBatch batch(device);

    batch.Begin(SpriteSortMode::Deferred, static_cast<const BlendState*>(nullptr),
                nullptr, nullptr, nullptr, nullptr);
    batch.End();

    EXPECT_EQ(device.getBlendStateProperty().getColorDestinationBlendProperty(),
              BlendState::AlphaBlend.getColorDestinationBlendProperty());
}

TEST(SpriteBatchTest, BeginSevenParameterNullBlendUsesAlphaBlend)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Matrix;
    GraphicsDevice device;
    device.setBlendStateProperty(BlendState::Opaque);
    SpriteBatch batch(device);

    batch.Begin(SpriteSortMode::Deferred, static_cast<const BlendState*>(nullptr),
                nullptr, nullptr, nullptr, nullptr, Matrix::getIdentityProperty());
    batch.End();

    EXPECT_EQ(device.getBlendStateProperty().getColorDestinationBlendProperty(),
              BlendState::AlphaBlend.getColorDestinationBlendProperty());
}

TEST(SpriteBatchTest, DeferredBeginAppliesRenderStatesOnlyWhenEndFlushes)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::CullMode;
    using Microsoft::Xna::Framework::Graphics::DepthStencilState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Graphics::RasterizerState;
    using Microsoft::Xna::Framework::Graphics::SamplerState;

    GraphicsDevice device;
    device.setBlendStateProperty(BlendState::Opaque);
    device.getSamplerStatesProperty()[0] = SamplerState::PointWrap;
    device.setDepthStencilStateProperty(DepthStencilState::Default);
    device.setRasterizerStateProperty(RasterizerState::CullNone);
    SpriteBatch batch(device);

    batch.Begin(SpriteSortMode::Deferred, BlendState::Additive, &SamplerState::PointClamp,
                &DepthStencilState::None, &RasterizerState::CullClockwise);

    EXPECT_EQ(device.getBlendStateProperty().getColorDestinationBlendProperty(),
              BlendState::Opaque.getColorDestinationBlendProperty());
    EXPECT_EQ(device.getSamplerStatesProperty()[0].getAddressUProperty(),
              SamplerState::PointWrap.getAddressUProperty());
    EXPECT_TRUE(device.getDepthStencilStateProperty().getDepthBufferEnableProperty());
    EXPECT_EQ(device.getRasterizerStateProperty().getCullModeProperty(), CullMode::None);

    batch.End();

    EXPECT_EQ(device.getBlendStateProperty().getColorDestinationBlendProperty(),
              BlendState::Additive.getColorDestinationBlendProperty());
    EXPECT_EQ(device.getSamplerStatesProperty()[0].getAddressUProperty(),
              SamplerState::PointClamp.getAddressUProperty());
    EXPECT_FALSE(device.getDepthStencilStateProperty().getDepthBufferEnableProperty());
    EXPECT_EQ(device.getRasterizerStateProperty().getCullModeProperty(), CullMode::CullClockwiseFace);
}

TEST(SpriteBatchTest, DeferredSamplerReadsEveryPropertyAtEndBoundary)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::SamplerState;
    using Microsoft::Xna::Framework::Graphics::TextureAddressMode;
    using Microsoft::Xna::Framework::Graphics::TextureFilter;

    auto renderer = std::make_unique<RecordingSamplerSpriteBatchRenderer>();
    RecordingSamplerSpriteBatchRenderer* const recording = renderer.get();
    SpriteBatch batch(std::move(renderer));
    SamplerState sampler = SamplerState::PointClamp;

    batch.Begin(SpriteSortMode::Deferred, &BlendState::Opaque, &sampler, nullptr, nullptr);
    sampler.setFilterProperty(TextureFilter::MinLinearMagPointMipLinear);
    sampler.setAddressUProperty(TextureAddressMode::Wrap);
    sampler.setAddressVProperty(TextureAddressMode::Mirror);
    sampler.setAddressWProperty(TextureAddressMode::Mirror);
    sampler.setMaxAnisotropyProperty(11);
    sampler.setMaxMipLevelProperty(3);
    sampler.setMipMapLevelOfDetailBiasProperty(-0.75f);
    batch.End();

    EXPECT_EQ(recording->filter,
              static_cast<int>(TextureFilter::MinLinearMagPointMipLinear));
    EXPECT_EQ(recording->addressU, static_cast<int>(TextureAddressMode::Wrap));
    EXPECT_EQ(recording->addressV, static_cast<int>(TextureAddressMode::Mirror));
    // RRC-041: W reaches a renderer that implements only SetSamplerAddressW.
    EXPECT_EQ(recording->addressW, static_cast<int>(TextureAddressMode::Mirror));
    EXPECT_EQ(recording->maxAnisotropy, 11);
    EXPECT_EQ(recording->maxMipLevel, 3);
    EXPECT_FLOAT_EQ(recording->lodBias, -0.75f);
}

TEST(SpriteBatchTest, InvalidSamplerEnumsUseXnaFallbacksOnPrivateRendererChannel)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::SamplerState;
    using Microsoft::Xna::Framework::Graphics::TextureAddressMode;
    using Microsoft::Xna::Framework::Graphics::TextureFilter;

    auto renderer = std::make_unique<RecordingSamplerSpriteBatchRenderer>();
    RecordingSamplerSpriteBatchRenderer* const recording = renderer.get();
    SpriteBatch batch(std::move(renderer));
    SamplerState sampler;
    sampler.setFilterProperty(static_cast<TextureFilter>(12345));
    sampler.setAddressUProperty(static_cast<TextureAddressMode>(12345));
    sampler.setAddressVProperty(static_cast<TextureAddressMode>(12345));
    sampler.setAddressWProperty(static_cast<TextureAddressMode>(12345));

    batch.Begin(SpriteSortMode::Deferred, &BlendState::Opaque, &sampler, nullptr, nullptr);
    EXPECT_EQ(recording->filter, static_cast<int>(TextureFilter::Linear));
    EXPECT_EQ(recording->addressU, static_cast<int>(TextureAddressMode::Wrap));
    EXPECT_EQ(recording->addressV, static_cast<int>(TextureAddressMode::Wrap));
    EXPECT_EQ(recording->addressW, static_cast<int>(TextureAddressMode::Wrap));
    batch.End();

    EXPECT_EQ(recording->filter, static_cast<int>(TextureFilter::Linear));
    EXPECT_EQ(recording->addressU, static_cast<int>(TextureAddressMode::Wrap));
    EXPECT_EQ(recording->addressV, static_cast<int>(TextureAddressMode::Wrap));
}

TEST(SpriteBatchTest, DeferredEndReadsLateMutationsFromEveryStatePayload)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::ColorWriteChannels;
    using Microsoft::Xna::Framework::Graphics::CullMode;
    using Microsoft::Xna::Framework::Graphics::DepthStencilState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Graphics::RasterizerState;
    using Microsoft::Xna::Framework::Graphics::SamplerState;
    using Microsoft::Xna::Framework::Graphics::TextureAddressMode;

    GraphicsDevice device;
    SpriteBatch batch(device);
    BlendState blend;
    SamplerState sampler;
    DepthStencilState depth;
    RasterizerState rasterizer;

    batch.Begin(SpriteSortMode::Deferred, &blend, &sampler, &depth, &rasterizer);
    blend.setColorWriteChannelsProperty(ColorWriteChannels::None);
    sampler.setAddressUProperty(TextureAddressMode::Mirror);
    depth.setDepthBufferEnableProperty(false);
    rasterizer.setCullModeProperty(CullMode::None);
    batch.End();

    EXPECT_EQ(device.getBlendStateProperty().getColorWriteChannelsProperty(),
              ColorWriteChannels::None);
    EXPECT_EQ(device.getSamplerStatesProperty()[0].getAddressUProperty(),
              TextureAddressMode::Mirror);
    EXPECT_FALSE(device.getDepthStencilStateProperty().getDepthBufferEnableProperty());
    EXPECT_EQ(device.getRasterizerStateProperty().getCullModeProperty(), CullMode::None);

    EXPECT_THROW(blend.setColorWriteChannelsProperty(ColorWriteChannels::All),
                 System::InvalidOperationException);
    EXPECT_THROW(sampler.setAddressUProperty(TextureAddressMode::Clamp),
                 System::InvalidOperationException);
    EXPECT_THROW(depth.setDepthBufferEnableProperty(true), System::InvalidOperationException);
    EXPECT_THROW(rasterizer.setCullModeProperty(CullMode::CullClockwiseFace),
                 System::InvalidOperationException);
}

TEST_P(SpriteBatchBlendReferenceTest, DeferredEndObservesAndBindsTheOriginalBlend)
{
    using Microsoft::Xna::Framework::Graphics::ColorWriteChannels;
    GraphicsDevice device;
    SpriteBatch batch(device);
    BlendState blend;
    Begin(batch, SpriteSortMode::Deferred, blend);
    EXPECT_EQ(blend.getGraphicsDeviceProperty(), nullptr);
    blend.setColorWriteChannelsProperty(ColorWriteChannels::None);
    batch.End();
    EXPECT_EQ(device.getBlendStateProperty().getColorWriteChannelsProperty(), ColorWriteChannels::None);
    EXPECT_EQ(blend.getGraphicsDeviceProperty(), &device);
    EXPECT_THROW(blend.setColorWriteChannelsProperty(ColorWriteChannels::All),
                 System::InvalidOperationException);
}

TEST_P(SpriteBatchBlendReferenceTest, ImmediateBeginBindsTheOriginalBlend)
{
    GraphicsDevice device;
    SpriteBatch batch(device);
    BlendState blend;
    Begin(batch, SpriteSortMode::Immediate, blend);
    EXPECT_EQ(blend.getGraphicsDeviceProperty(), &device);
    EXPECT_THROW(blend.setMultiSampleMaskProperty(0), System::InvalidOperationException);
    EXPECT_NO_THROW(batch.End());
}

TEST_P(SpriteBatchBlendReferenceTest, ImmediateBeginRefusesTheDisposedOriginal)
{
    GraphicsDevice device;
    SpriteBatch batch(device);
    BlendState blend;
    blend.Dispose();
    EXPECT_THROW(Begin(batch, SpriteSortMode::Immediate, blend), System::ObjectDisposedException);
}

TEST_P(SpriteBatchBlendReferenceTest, DeferredEndObservesDisposalAfterBegin)
{
    GraphicsDevice device;
    SpriteBatch batch(device);
    BlendState blend;
    Begin(batch, SpriteSortMode::Deferred, blend);
    blend.Dispose();
    EXPECT_THROW(batch.End(), System::ObjectDisposedException);
}

TEST_P(SpriteBatchBlendReferenceTest, DeferredBatchRetainsThePayloadAfterSourceScopeEnds)
{
    using Microsoft::Xna::Framework::Graphics::ColorWriteChannels;
    GraphicsDevice device;
    SpriteBatch batch(device);
    {
        BlendState blend;
        blend.setColorWriteChannelsProperty(ColorWriteChannels::None);
        Begin(batch, SpriteSortMode::Deferred, blend);
    }
    EXPECT_NO_THROW(batch.End());
    EXPECT_EQ(device.getBlendStateProperty().getColorWriteChannelsProperty(), ColorWriteChannels::None);
}

INSTANTIATE_TEST_SUITE_P(AllOverloads, SpriteBatchBlendReferenceTest,
    testing::Values(BlendBeginOverload::SortAndBlend, BlendBeginOverload::States,
                    BlendBeginOverload::Effect, BlendBeginOverload::Transform),
    [](const testing::TestParamInfo<BlendBeginOverload>& info) {
        switch (info.param)
        {
            case BlendBeginOverload::SortAndBlend: return "SortAndBlend";
            case BlendBeginOverload::States: return "States";
            case BlendBeginOverload::Effect: return "Effect";
            case BlendBeginOverload::Transform: return "Transform";
        }
        return "Unknown";
    });

TEST(SpriteBatchTest, ImmediateBeginRejectsEveryDisposedStateFamily)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::DepthStencilState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Graphics::RasterizerState;
    using Microsoft::Xna::Framework::Graphics::SamplerState;

    GraphicsDevice device;
    {
        SpriteBatch batch(device);
        BlendState blend;
        blend.Dispose();
        EXPECT_THROW(batch.Begin(SpriteSortMode::Immediate, &blend, nullptr, nullptr, nullptr),
                     System::ObjectDisposedException);
    }
    {
        SpriteBatch batch(device);
        SamplerState sampler;
        sampler.Dispose();
        EXPECT_THROW(batch.Begin(SpriteSortMode::Immediate, &BlendState::Opaque, &sampler,
                                 nullptr, nullptr),
                     System::ObjectDisposedException);
        // XNA has not incremented either device counter or published the Begin/End pair when
        // Immediate SetRenderState fails, so this same object remains usable.
        EXPECT_NO_THROW(batch.Begin());
        EXPECT_NO_THROW(batch.End());
    }
    {
        SpriteBatch batch(device);
        DepthStencilState depth;
        depth.Dispose();
        EXPECT_THROW(batch.Begin(SpriteSortMode::Immediate, &BlendState::Opaque, nullptr,
                                 &depth, nullptr),
                     System::ObjectDisposedException);
    }
    {
        SpriteBatch batch(device);
        RasterizerState rasterizer;
        rasterizer.Dispose();
        EXPECT_THROW(batch.Begin(SpriteSortMode::Immediate, &BlendState::Opaque, nullptr,
                                 nullptr, &rasterizer),
                     System::ObjectDisposedException);
    }
    {
        SpriteBatch batch(device);
        ASSERT_NO_THROW(batch.Begin(SpriteSortMode::Immediate, &BlendState::Opaque,
                                    nullptr, nullptr, nullptr));
        EXPECT_NO_THROW(batch.End());
    }
}

TEST(SpriteBatchTest, DeferredEndRejectsDisposedStateAtBeginOrBeforeFlush)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Graphics::SamplerState;

    {
        GraphicsDevice device;
        SpriteBatch batch(device);
        SamplerState alreadyDisposed;
        alreadyDisposed.Dispose();
        ASSERT_NO_THROW(batch.Begin(SpriteSortMode::Deferred, &BlendState::Opaque,
                                    &alreadyDisposed, nullptr, nullptr));
        EXPECT_THROW(batch.End(), System::ObjectDisposedException);
        EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
        EXPECT_THROW(batch.End(), System::ObjectDisposedException);
    }

    {
        GraphicsDevice device;
        SpriteBatch batch(device);
        SamplerState disposedAfterBegin = SamplerState::PointClamp;
        ASSERT_NO_THROW(batch.Begin(SpriteSortMode::Deferred, &BlendState::Opaque,
                                    &disposedAfterBegin, nullptr, nullptr));
        disposedAfterBegin.Dispose();
        EXPECT_THROW(batch.End(), System::ObjectDisposedException);
        EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
        EXPECT_THROW(batch.End(), System::ObjectDisposedException);
    }

    {
        GraphicsDevice device;
        SpriteBatch batch(device);
        ASSERT_NO_THROW(batch.Begin(SpriteSortMode::Deferred, &BlendState::Opaque,
                                    nullptr, nullptr, nullptr));
        EXPECT_NO_THROW(batch.End());
    }
}

// SOFTWARE-351: recovered Microsoft XNA tracks active SpriteBatch pairs on GraphicsDevice. Any
// number of non-Immediate batches may coexist, but Immediate is mutually exclusive with every
// other active batch. A rejected cross-mode Begin must not itself become active.
TEST(SpriteBatchTest, GraphicsDeviceCoordinatesImmediateAcrossBatchInstances)
{
    GraphicsDevice device;
    SpriteBatch deferredA(device);
    SpriteBatch deferredB(device);
    SpriteBatch immediate(device);

    deferredA.Begin();
    deferredB.Begin();
    bool immediateRejected = false;
    try
    {
        immediate.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);
    }
    catch (const System::InvalidOperationException&)
    {
        immediateRejected = true;
    }
    EXPECT_TRUE(immediateRejected);
    if (!immediateRejected)
        immediate.End();
    deferredB.End();
    deferredA.End();

    immediate.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);
    bool deferredRejected = false;
    try
    {
        deferredA.Begin();
    }
    catch (const System::InvalidOperationException&)
    {
        deferredRejected = true;
    }
    EXPECT_TRUE(deferredRejected);
    if (!deferredRejected)
        deferredA.End();

    SpriteBatch secondImmediate(device);
    bool secondImmediateRejected = false;
    try
    {
        secondImmediate.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);
    }
    catch (const System::InvalidOperationException&)
    {
        secondImmediateRejected = true;
    }
    EXPECT_TRUE(secondImmediateRejected);
    if (!secondImmediateRejected)
        secondImmediate.End();
    immediate.End();

    EXPECT_NO_THROW(deferredA.Begin());
    EXPECT_NO_THROW(deferredA.End());
}

TEST(SpriteBatchTest, FailedDeferredEndRetainsDeviceBatchAccountingEvenAfterDispose)
{
    GraphicsDevice device;
    SamplerState disposed;
    disposed.Dispose();
    SpriteBatch poisoned(device);
    poisoned.Begin(SpriteSortMode::Deferred, &BlendState::AlphaBlend,
                   &disposed, nullptr, nullptr);
    EXPECT_THROW(poisoned.End(), System::ObjectDisposedException);

    SpriteBatch parallelDeferred(device);
    EXPECT_NO_THROW(parallelDeferred.Begin());
    EXPECT_NO_THROW(parallelDeferred.End());

    SpriteBatch immediate(device);
    EXPECT_THROW(immediate.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend),
                 System::InvalidOperationException);
    poisoned.Dispose();
    EXPECT_THROW(immediate.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend),
                 System::InvalidOperationException);
}

// --- Draw guard: throws when called before Begin (no-renderer batch) ---

TEST(SpriteBatchTest, DrawXYBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(batch.Draw(tex, 0.0f, 0.0f), System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawRectRectColorBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    Rectangle dest{0, 0, 32, 32};
    Rectangle src{0, 0, 32, 32};
    EXPECT_THROW(batch.Draw(tex, dest, src, Color::White), System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawRectRectColorRotOriEffLayerBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    Rectangle dest{0, 0, 32, 32};
    Rectangle src{0, 0, 32, 32};
    EXPECT_THROW(
        batch.Draw(tex, dest, src, Color::White, 0.0f, Vector2::getZeroProperty(),
                   SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

// --- DrawString guard: throws when called before Begin ---

static SpriteFont makeOrderingFont()
{
    // XNA Refresh SpriteFont.InternalDraw IL_012a-0132 looks up the character before
    // its Draw call (IL_0270) validates Begin. Use a real glyph to isolate the pair guard.
    const auto atlas = Texture2D::CreateWithRendererForTests(
        8, 8, std::make_shared<DummyTextureRenderer>(8, 8));
    return SpriteFont(atlas, {Rectangle(0, 0, 4, 6), Rectangle(4, 0, 4, 6)},
        {Rectangle(0, 0, 4, 6), Rectangle(0, 0, 4, 6)}, {u'h', u'i'}, 8, 0.0f,
        {Microsoft::Xna::Framework::Vector3(0, 4, 0),
         Microsoft::Xna::Framework::Vector3(0, 4, 0)}, std::nullopt);
}

TEST(SpriteBatchTest, DrawStringStdStringBeforeBeginThrows)
{
    SpriteBatch batch;
    SpriteFont font = makeOrderingFont();
    EXPECT_THROW(
        batch.DrawString(font, std::string("hi"), Vector2::getZeroProperty(), Color::White),
        System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawStringScalarScaleBeforeBeginThrows)
{
    SpriteBatch batch;
    SpriteFont font = makeOrderingFont();
    EXPECT_THROW(
        batch.DrawString(font, std::string("hi"), Vector2::getZeroProperty(), Color::White,
                         0.0f, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawStringVec2ScaleBeforeBeginThrows)
{
    SpriteBatch batch;
    SpriteFont font = makeOrderingFont();
    EXPECT_THROW(
        batch.DrawString(font, std::string("hi"), Vector2::getZeroProperty(), Color::White,
                         0.0f, Vector2::getZeroProperty(), Vector2(1.0f, 1.0f),
                         SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

// -----------------------------------------------------------------------
// Tasks 151–156: formerly-stubbed Draw overloads — guard throws
// -----------------------------------------------------------------------

TEST(SpriteBatchTest, DrawVec2ColorBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(batch.Draw(tex, Vector2::getZeroProperty(), Color::White), System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawVec2OptSrcColorBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(batch.Draw(tex, Vector2::getZeroProperty(), std::optional<Rectangle>{}, Color::White),
                 System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawVec2OptSrcColorRotOriScaleEffLayerBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(
        batch.Draw(tex, Vector2::getZeroProperty(), std::optional<Rectangle>{}, Color::White,
                   0.0f, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawVec2OptSrcColorRotOriVec2ScaleEffLayerBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(
        batch.Draw(tex, Vector2::getZeroProperty(), std::optional<Rectangle>{}, Color::White,
                   0.0f, Vector2::getZeroProperty(), Vector2(1.0f, 1.0f), SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawRectColorBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(batch.Draw(tex, Rectangle(0, 0, 32, 32), Color::White),
                 System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawRectOptSrcColorBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(
        batch.Draw(tex, Rectangle(0, 0, 32, 32), std::optional<Rectangle>{}, Color::White),
        System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawRectOptSrcColorRotOriEffLayerBeforeBeginThrows)
{
    SpriteBatch batch;
    Texture2D tex;
    EXPECT_THROW(
        batch.Draw(tex, Rectangle(0, 0, 32, 32), std::optional<Rectangle>{}, Color::White,
                   0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

// -----------------------------------------------------------------------
// Tasks 157–159: DrawString(StringBuilder,…) — guard throws
// -----------------------------------------------------------------------

TEST(SpriteBatchTest, DrawStringStringBuilderBeforeBeginThrows)
{
    SpriteBatch batch;
    SpriteFont font = makeOrderingFont();
    System::Text::StringBuilder sb;
    sb.Append("hi");
    EXPECT_THROW(batch.DrawString(font, sb, Vector2::getZeroProperty(), Color::White),
                 System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawStringStringBuilderScalarScaleBeforeBeginThrows)
{
    SpriteBatch batch;
    SpriteFont font = makeOrderingFont();
    System::Text::StringBuilder sb;
    sb.Append("hi");
    EXPECT_THROW(
        batch.DrawString(font, sb, Vector2::getZeroProperty(), Color::White,
                         0.0f, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

TEST(SpriteBatchTest, DrawStringStringBuilderVec2ScaleBeforeBeginThrows)
{
    SpriteBatch batch;
    SpriteFont font = makeOrderingFont();
    System::Text::StringBuilder sb;
    sb.Append("hi");
    EXPECT_THROW(
        batch.DrawString(font, sb, Vector2::getZeroProperty(), Color::White,
                         0.0f, Vector2::getZeroProperty(), Vector2(1.0f, 1.0f), SpriteEffects::None, 0.0f),
        System::InvalidOperationException);
}

// -----------------------------------------------------------------------
// Tasks 161–166: sort-mode enum values and Begin/End guard behaviour
// -----------------------------------------------------------------------

TEST(SpriteBatchTest, BeginTwiceWithoutEndThrows)
{
    SpriteBatch batch;
    batch.Begin();
    EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
}

TEST(SpriteBatchTest, OrderingErrorsUseXnaInvalidOperationException)
{
    SpriteBatch batch;
    Texture2D texture;

    EXPECT_THROW(batch.End(), System::InvalidOperationException);
    EXPECT_THROW(batch.Draw(texture, Vector2::getZeroProperty(), Color::White),
                 System::InvalidOperationException);

    batch.Begin();
    EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
    batch.End();
}

TEST(SpriteBatchTest, BeginEndBeginEndDoesNotThrow)
{
    SpriteBatch batch;
    EXPECT_NO_THROW({
        batch.Begin();
        batch.End();
        batch.Begin();
        batch.End();
    });
}

TEST(SpriteBatchTest, EndExceptionDoesNotLeaveBatchActive)
{
    auto renderer = std::make_unique<ThrowOnceEndSpriteBatchRenderer>();
    SpriteBatch batch(std::move(renderer));

    batch.Begin();
    EXPECT_THROW(batch.End(), std::runtime_error);
    EXPECT_NO_THROW(batch.Begin());
    EXPECT_NO_THROW(batch.End());
}

TEST(SpriteBatchLifecycleTest, DisposeReleasesRendererAndIsIdempotent)
{
    bool rendererDestroyed = false;
    int disposingEvents = 0;
    SpriteBatch batch(
        std::make_unique<DestructionTrackingSpriteBatchRenderer>(rendererDestroyed));
    batch.Disposing += [&disposingEvents](System::Object*, const System::EventArgs&) {
        ++disposingEvents;
    };

    batch.Begin();
    batch.Dispose();

    EXPECT_TRUE(batch.getIsDisposedProperty());
    EXPECT_TRUE(rendererDestroyed);
    EXPECT_EQ(disposingEvents, 1);

    EXPECT_NO_THROW(batch.Dispose());
    EXPECT_EQ(disposingEvents, 1);
}

TEST(SpriteBatchLifecycleTest, DisposedClosedBatchRetainsPairValidation)
{
    SpriteBatch batch;
    Texture2D texture;
    batch.Dispose();

    EXPECT_THROW(batch.End(), System::InvalidOperationException);
    EXPECT_THROW(batch.Draw(texture, 0.0f, 0.0f), System::InvalidOperationException);
    EXPECT_NO_THROW(batch.Begin());
    EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
    // XNA faults in its destroyed SpriteEffect at this boundary; CNA fails safely.
    EXPECT_THROW(batch.End(), System::ObjectDisposedException);
}

TEST(SpriteBatchLifecycleTest, DisposedImmediateEndReleasesAccounting)
{
    GraphicsDevice device;
    Texture2D texture(device, 1, 1);
    SpriteBatch batch(device);
    SpriteBatch other(device);
    batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);
    batch.Dispose();
    EXPECT_THROW(other.Begin(), System::InvalidOperationException);
    try
    {
        batch.Draw(texture, Vector2::getZeroProperty(), Color::White);
        FAIL() << "A disposed Immediate batch must not submit native draws";
    }
    catch (const System::ObjectDisposedException& error)
    {
        EXPECT_EQ(error.getObjectNameProperty(), "DynamicVertexBuffer");
    }
    EXPECT_NO_THROW(batch.End());
    EXPECT_THROW(batch.End(), System::InvalidOperationException);
    EXPECT_NO_THROW(other.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend));
    EXPECT_NO_THROW(other.End());
    EXPECT_NO_THROW(batch.Begin());
    EXPECT_NO_THROW(batch.Draw(texture, Vector2::getZeroProperty(), Color::White));
    EXPECT_THROW(batch.End(), System::ObjectDisposedException);
}

TEST(SpriteBatchLifecycleTest, DisposedDeferredQueueRetainsTextureAndAccounting)
{
    GraphicsDevice device;
    SpriteBatch batch(device);
    SpriteBatch other(device);
    std::weak_ptr<CNA::Internal::Renderers::ITextureRenderer> retained;
    batch.Begin();
    {
        Texture2D texture(device, 1, 1);
        retained = texture.GetRendererWeak();
        batch.Draw(texture, Vector2::getZeroProperty(), Color::White);
        batch.Dispose();
        EXPECT_NO_THROW(batch.Draw(texture, Vector2::getZeroProperty(), Color::White));
    }
    EXPECT_FALSE(retained.expired());
    EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
    EXPECT_THROW(batch.End(), System::ObjectDisposedException);
    EXPECT_THROW(other.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend),
                 System::InvalidOperationException);
    EXPECT_NO_THROW(batch.Dispose());
    EXPECT_FALSE(retained.expired());
}

TEST(SpriteBatchLifecycleTest, DisposedImmediateBeginDoesNotPublishPair)
{
    GraphicsDevice device;
    SpriteBatch batch(device);
    SpriteBatch other(device);
    batch.Dispose();
    EXPECT_THROW(batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend),
                 System::ObjectDisposedException);
    EXPECT_THROW(batch.End(), System::InvalidOperationException);
    EXPECT_NO_THROW(other.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend));
    EXPECT_NO_THROW(other.End());
    EXPECT_NO_THROW(batch.Begin());
}

// -----------------------------------------------------------------------
// Task 411: mock/recording ISpriteBatchRenderer for deterministic unit tests
//
// Proves the new renderer-injecting constructor + RecordingSpriteBatchRenderer work end-to-end,
// without a GraphicsDevice or real graphics context. Tasks 412-416 build the actual
// per-SpriteSortMode assertions (Immediate flush timing, Deferred order preservation, Texture
// grouping, FrontToBack/BackToFront ordering) on top of this same infrastructure.
// -----------------------------------------------------------------------

TEST(SpriteBatchRendererInjectionTest, ConstructingWithRendererDoesNotThrow)
{
    EXPECT_NO_THROW(SpriteBatch batch(std::make_unique<RecordingSpriteBatchRenderer>()));
}

TEST(SpriteBatchRendererInjectionTest, BeginDispatchesToRenderer)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    batch.Begin();

    EXPECT_EQ(rec->beginCount, 1);
    EXPECT_EQ(rec->endCount, 0);
}

TEST(SpriteBatchRendererInjectionTest, EndDispatchesToRenderer)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    batch.Begin();
    batch.End();

    EXPECT_EQ(rec->beginCount, 1);
    EXPECT_EQ(rec->endCount, 1);
}

TEST(SpriteBatchRendererInjectionTest, DrawIsRecordedWithExactParameters)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(16, 16);
    Texture2D tex = Texture2D::CreateWithRendererForTests(16, 16,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    const Rectangle dest(10, 20, 16, 16);
    const Rectangle src(0, 0, 16, 16);
    const Color color(1, 2, 3, 4);
    const Vector2 origin(1.5f, 2.5f);

    batch.Begin();
    batch.Draw(tex, dest, src, color, 0.75f, origin, SpriteEffects::FlipHorizontally, 0.25f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 1u);
    const auto& call = rec->drawCalls[0];
    EXPECT_EQ(call.texture, &texRenderer);
    EXPECT_EQ(call.destinationRectangle, dest);
    EXPECT_EQ(call.sourceRectangle, src);
    EXPECT_EQ(call.color, color);
    EXPECT_FLOAT_EQ(call.rotation, 0.75f);
    EXPECT_EQ(call.origin, origin);
    EXPECT_EQ(call.effects, SpriteEffects::FlipHorizontally);
    EXPECT_FLOAT_EQ(call.layerDepth, 0.25f);
}

// Task 922: the real, XNA-faithful 7th SpriteBatch::Draw overload -- Rectangle destination +
// optional (nullable) Rectangle source + rotation/origin/effects/depth. FNA's real equivalent
// takes Rectangle? sourceRectangle (src/Graphics/SpriteBatch.cs); the pre-existing CNAEXT overload
// wrongly required a non-optional Rectangle instead.

TEST(SpriteBatchRendererInjectionTest, DrawRectOptSrcRotOriEffLayerWithSourceIsRecordedWithExactParameters)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(16, 16);
    Texture2D tex = Texture2D::CreateWithRendererForTests(16, 16,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    const Rectangle dest(10, 20, 16, 16);
    const Rectangle src(2, 3, 8, 8);
    const Color color(1, 2, 3, 4);
    const Vector2 origin(1.5f, 2.5f);

    batch.Begin();
    batch.Draw(tex, dest, std::optional<Rectangle>(src), color, 0.75f, origin,
               SpriteEffects::FlipHorizontally, 0.25f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 1u);
    const auto& call = rec->drawCalls[0];
    EXPECT_EQ(call.texture, &texRenderer);
    EXPECT_EQ(call.destinationRectangle, dest);
    EXPECT_EQ(call.sourceRectangle, src);
    EXPECT_EQ(call.color, color);
    EXPECT_FLOAT_EQ(call.rotation, 0.75f);
    EXPECT_EQ(call.origin, origin);
    EXPECT_EQ(call.effects, SpriteEffects::FlipHorizontally);
    EXPECT_FLOAT_EQ(call.layerDepth, 0.25f);
}

TEST(SpriteBatchRendererInjectionTest, DrawRectOptSrcRotOriEffLayerWithNulloptDrawsWholeTexture)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(16, 16);
    Texture2D tex = Texture2D::CreateWithRendererForTests(16, 16,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    const Rectangle dest(10, 20, 16, 16);
    const Color color(1, 2, 3, 4);
    const Vector2 origin(1.5f, 2.5f);

    batch.Begin();
    batch.Draw(tex, dest, std::optional<Rectangle>{}, color, 0.75f, origin,
               SpriteEffects::FlipHorizontally, 0.25f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 1u);
    const auto& call = rec->drawCalls[0];
    EXPECT_EQ(call.destinationRectangle, dest);
    EXPECT_EQ(call.sourceRectangle, Rectangle(0, 0, 16, 16));
    EXPECT_EQ(call.color, color);
    EXPECT_FLOAT_EQ(call.rotation, 0.75f);
    EXPECT_EQ(call.origin, origin);
    EXPECT_EQ(call.effects, SpriteEffects::FlipHorizontally);
    EXPECT_FLOAT_EQ(call.layerDepth, 0.25f);
}

TEST(SpriteBatchRendererInjectionTest, DistinctTexturesProduceDistinctRecordedPointers)
{
    // SpriteSortMode::Texture (Task 414) sorts by the Texture2D*, and flushSingle() forwards
    // the underlying ITextureRenderer& — this test proves 2 distinct Texture2D instances are
    // observable as 2 distinct renderer pointers through the recording renderer, the precondition
    // Task 414's grouping assertion depends on.
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer rendererA(4, 4);
    DummyTextureRenderer rendererB(8, 8);
    Texture2D texA = Texture2D::CreateWithRendererForTests(4, 4,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererA, [](auto*) {}));
    Texture2D texB = Texture2D::CreateWithRendererForTests(8, 8,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererB, [](auto*) {}));

    batch.Begin();
    batch.Draw(texA, 0.0f, 0.0f);
    batch.Draw(texB, 0.0f, 0.0f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 2u);
    EXPECT_EQ(rec->drawCalls[0].texture, &rendererA);
    EXPECT_EQ(rec->drawCalls[1].texture, &rendererB);
    EXPECT_NE(rec->drawCalls[0].texture, rec->drawCalls[1].texture);
}

// -----------------------------------------------------------------------
// Task 412: complete tests for SpriteSortMode::Immediate (Task 161 dependency)
//
// FNA/XNA's contract for SpriteSortMode::Immediate is that each sprite is submitted to the
// graphics device the instant Draw() is called, rather than being queued and flushed in a batch
// at End() (the behaviour every other sort mode uses). This must be observable BEFORE End() is
// ever called -- a renderer that only flushes at End() would pass every other SpriteBatch test in
// this file (which all read the recording after End()) while still violating Immediate's actual
// contract, so the assertion here is placed deliberately between Draw() and End().
// -----------------------------------------------------------------------

TEST(SpriteBatchSortModeTest, ImmediateFlushesInsideDrawBeforeEnd)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;

    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(4, 4);
    Texture2D tex = Texture2D::CreateWithRendererForTests(4, 4,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);
    batch.Draw(tex, 0.0f, 0.0f);

    // The critical assertion: the draw must already be recorded here, before End() runs.
    ASSERT_EQ(rec->drawCalls.size(), 1u);
    EXPECT_EQ(rec->drawCalls[0].texture, &texRenderer);

    batch.End();

    // End() must not re-flush or duplicate the already-immediate draw.
    EXPECT_EQ(rec->drawCalls.size(), 1u);
}

TEST(SpriteBatchSortModeTest, ImmediateFlushesEachDrawSeparatelyInCallOrder)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;

    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer rendererA(4, 4);
    DummyTextureRenderer rendererB(8, 8);
    Texture2D texA = Texture2D::CreateWithRendererForTests(4, 4,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererA, [](auto*) {}));
    Texture2D texB = Texture2D::CreateWithRendererForTests(8, 8,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererB, [](auto*) {}));

    batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);

    batch.Draw(texA, 0.0f, 0.0f);
    ASSERT_EQ(rec->drawCalls.size(), 1u);
    EXPECT_EQ(rec->drawCalls[0].texture, &rendererA);

    batch.Draw(texB, 0.0f, 0.0f);
    ASSERT_EQ(rec->drawCalls.size(), 2u);
    EXPECT_EQ(rec->drawCalls[1].texture, &rendererB);

    batch.End();
    EXPECT_EQ(rec->drawCalls.size(), 2u);
}

TEST(SpriteBatchSortModeTest, DeferredDoesNotFlushBeforeEnd)
{
    // Negative control: proves the test methodology above actually discriminates Immediate from
    // the default (Deferred) mode, rather than every mode happening to flush eagerly.
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(4, 4);
    Texture2D tex = Texture2D::CreateWithRendererForTests(4, 4,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    batch.Begin(); // default: SpriteSortMode::Deferred
    batch.Draw(tex, 0.0f, 0.0f);

    EXPECT_EQ(rec->drawCalls.size(), 0u);

    batch.End();
    EXPECT_EQ(rec->drawCalls.size(), 1u);
}

TEST(SpriteBatchSortModeTest, DeferredRetainsTextureRendererThroughEnd)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));
    auto textureRenderer = std::make_shared<DummyTextureRenderer>(4, 4);
    std::weak_ptr<DummyTextureRenderer> lifetime = textureRenderer;

    batch.Begin();
    {
        Texture2D texture = Texture2D::CreateWithRendererForTests(
            4, 4, std::move(textureRenderer));
        batch.Draw(texture, 1.0f, 2.0f);
    }

    EXPECT_FALSE(lifetime.expired());
    EXPECT_NO_THROW(batch.End());
    EXPECT_EQ(rec->drawCalls.size(), 1u);
    EXPECT_TRUE(lifetime.expired());
}

// -----------------------------------------------------------------------
// Task 413: complete tests for SpriteSortMode::Deferred (Task 162 dependency)
//
// FNA/XNA's contract for the default SpriteSortMode::Deferred is: no sort at all, sprites are
// delivered to the renderer in exactly their original Draw() submission order. flushBatch() only
// applies XNA's Array.Sort-equivalent path for BackToFront/FrontToBack/Texture -- Deferred skips
// straight to iterating spriteQueue_ in insertion order. Task 412's DeferredDoesNotFlushBeforeEnd
// already covers the "not flushed before End()" half of Deferred's contract; this covers the
// "preserves submission order" half.
// -----------------------------------------------------------------------

TEST(SpriteBatchSortModeTest, DeferredPreservesSubmissionOrder)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer rendererA(1, 1), rendererB(2, 2), rendererC(3, 3);
    Texture2D texA = Texture2D::CreateWithRendererForTests(1, 1,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererA, [](auto*) {}));
    Texture2D texB = Texture2D::CreateWithRendererForTests(2, 2,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererB, [](auto*) {}));
    Texture2D texC = Texture2D::CreateWithRendererForTests(3, 3,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererC, [](auto*) {}));

    // Deliberately submitted in an order that does NOT match any sort key (not sorted by
    // texture pointer, not sorted by any layerDepth since none is set here) -- if flushBatch()
    // accidentally applied a sort for Deferred, this submission order would very likely change.
    batch.Begin(); // default: SpriteSortMode::Deferred
    batch.Draw(texC, 0.0f, 0.0f);
    batch.Draw(texA, 0.0f, 0.0f);
    batch.Draw(texB, 0.0f, 0.0f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 3u);
    EXPECT_EQ(rec->drawCalls[0].texture, &rendererC);
    EXPECT_EQ(rec->drawCalls[1].texture, &rendererA);
    EXPECT_EQ(rec->drawCalls[2].texture, &rendererB);
}

// -----------------------------------------------------------------------
// Task 414: complete tests for SpriteSortMode::Texture (Task 163 dependency)
//
// Microsoft XNA sorts an index array with .NET Framework 4's Array.Sort<T>. That implementation
// is deliberately not stable: for three entries it reverses the two outer equal keys while still
// grouping them. Which texture group comes first remains pointer-identity dependent.
// -----------------------------------------------------------------------

TEST(SpriteBatchSortModeTest, TextureGroupsDrawsAndMatchesXnaEqualKeyOrdering)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer rendererA(1, 1), rendererB(2, 2);
    Texture2D texA = Texture2D::CreateWithRendererForTests(1, 1,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererA, [](auto*) {}));
    Texture2D texB = Texture2D::CreateWithRendererForTests(2, 2,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&rendererB, [](auto*) {}));

    // Alternating submission order (A, B, A) -- deliberately interleaved so a no-op/Deferred-like
    // implementation would leave B sandwiched between the 2 A draws. The 2 A draws use distinct
    // dest-rect X coordinates (1 and 3) purely as a submission-order marker, unrelated to sorting.
    batch.Begin(SpriteSortMode::Texture, Microsoft::Xna::Framework::Graphics::BlendState::AlphaBlend);
    batch.Draw(texA, Rectangle(1, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White);
    batch.Draw(texB, Rectangle(2, 0, 2, 2), Rectangle(0, 0, 2, 2), Color::White);
    batch.Draw(texA, Rectangle(3, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 3u);

    std::vector<std::size_t> aIndices, bIndices;
    for (std::size_t i = 0; i < rec->drawCalls.size(); ++i)
    {
        if (rec->drawCalls[i].texture == &rendererA) aIndices.push_back(i);
        else if (rec->drawCalls[i].texture == &rendererB) bIndices.push_back(i);
    }
    ASSERT_EQ(aIndices.size(), 2u);
    ASSERT_EQ(bIndices.size(), 1u);

    // Grouped: the 2 A draws must be adjacent, regardless of whether A sorts before or after B
    // (that depends on runtime pointer addresses, not something this test can or should assume).
    EXPECT_EQ(aIndices[1], aIndices[0] + 1);

    // Array.Sort's three-element quicksort reverses the two equal A entries. This exact behavior
    // is visible in Microsoft XNA when overlapping equal-key sprites use distinct colors.
    EXPECT_EQ(rec->drawCalls[aIndices[0]].destinationRectangle.X, 3);
    EXPECT_EQ(rec->drawCalls[aIndices[1]].destinationRectangle.X, 1);
}

// -----------------------------------------------------------------------
// Task 415: complete tests for SpriteSortMode::FrontToBack (Task 164 dependency)
//
// XNA's contract for SpriteSortMode::FrontToBack is: sprites are sorted by ASCENDING layerDepth
// (smaller depth == closer to the camera == drawn first). Equal/unordered cases are pinned below.
// -----------------------------------------------------------------------

TEST(SpriteBatchSortModeTest, FrontToBackSortsByAscendingLayerDepth)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;

    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(4, 4);
    Texture2D tex = Texture2D::CreateWithRendererForTests(4, 4,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    // graphics Task 164's example depths (0.5, 0.1, 0.9), deliberately submitted out
    // of order. Each dest-rect X coordinate (50/10/90) mirrors its own depth*100, purely as a
    // human-readable marker for which recorded call came from which Draw() call.
    batch.Begin(SpriteSortMode::FrontToBack, BlendState::AlphaBlend);
    batch.Draw(tex, Rectangle(50, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White,
               0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.5f);
    batch.Draw(tex, Rectangle(10, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White,
               0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.1f);
    batch.Draw(tex, Rectangle(90, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White,
               0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.9f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 3u);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].layerDepth, 0.1f);
    EXPECT_EQ(rec->drawCalls[0].destinationRectangle.X, 10);
    EXPECT_FLOAT_EQ(rec->drawCalls[1].layerDepth, 0.5f);
    EXPECT_EQ(rec->drawCalls[1].destinationRectangle.X, 50);
    EXPECT_FLOAT_EQ(rec->drawCalls[2].layerDepth, 0.9f);
    EXPECT_EQ(rec->drawCalls[2].destinationRectangle.X, 90);
}

// -----------------------------------------------------------------------
// Task 416: complete tests for SpriteSortMode::BackToFront (Task 165 dependency)
//
// XNA's contract for SpriteSortMode::BackToFront is: sprites are sorted by DESCENDING
// layerDepth (larger depth == farther from the camera == drawn first, so nearer sprites composite
// on top). This reuses Task 415's three distinct depths with the expected order reversed;
// equal/unordered cases are pinned separately below.
// -----------------------------------------------------------------------

TEST(SpriteBatchSortModeTest, BackToFrontSortsByDescendingLayerDepth)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;

    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(4, 4);
    Texture2D tex = Texture2D::CreateWithRendererForTests(4, 4,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    batch.Begin(SpriteSortMode::BackToFront, BlendState::AlphaBlend);
    batch.Draw(tex, Rectangle(50, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White,
               0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.5f);
    batch.Draw(tex, Rectangle(10, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White,
               0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.1f);
    batch.Draw(tex, Rectangle(90, 0, 1, 1), Rectangle(0, 0, 1, 1), Color::White,
               0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.9f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 3u);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].layerDepth, 0.9f);
    EXPECT_EQ(rec->drawCalls[0].destinationRectangle.X, 90);
    EXPECT_FLOAT_EQ(rec->drawCalls[1].layerDepth, 0.5f);
    EXPECT_EQ(rec->drawCalls[1].destinationRectangle.X, 50);
    EXPECT_FLOAT_EQ(rec->drawCalls[2].layerDepth, 0.1f);
    EXPECT_EQ(rec->drawCalls[2].destinationRectangle.X, 10);
}

TEST(SpriteBatchSortModeTest, EqualDepthsMatchXnaArraySortOrdering)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;

    for (const SpriteSortMode mode : {SpriteSortMode::FrontToBack, SpriteSortMode::BackToFront})
    {
        auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
        RecordingSpriteBatchRenderer* rec = renderer.get();
        SpriteBatch batch(std::move(renderer));

        DummyTextureRenderer texRenderer(1, 1);
        Texture2D texture = Texture2D::CreateWithRendererForTests(
            1, 1,
            std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
                &texRenderer, [](auto*) {}));

        batch.Begin(mode, BlendState::AlphaBlend);
        for (int marker = 1; marker <= 3; ++marker)
        {
            batch.Draw(texture, Rectangle(marker, 0, 1, 1), Rectangle(0, 0, 1, 1),
                       Color::White, 0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.5f);
        }
        batch.End();

        ASSERT_EQ(rec->drawCalls.size(), 3u);
        EXPECT_EQ(rec->drawCalls[0].destinationRectangle.X, 3);
        EXPECT_EQ(rec->drawCalls[1].destinationRectangle.X, 2);
        EXPECT_EQ(rec->drawCalls[2].destinationRectangle.X, 1);
    }
}

TEST(SpriteBatchSortModeTest, InvalidNonzeroModeThrowsNotSupportedBeforeDrawing)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;

    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRenderer(4, 4);
    Texture2D tex = Texture2D::CreateWithRendererForTests(
        4, 4,
        std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(&texRenderer, [](auto*) {}));

    batch.Begin(static_cast<SpriteSortMode>(5), BlendState::AlphaBlend);
    batch.Draw(tex, 0.0f, 0.0f);

    EXPECT_THROW(batch.End(), System::NotSupportedException);
    EXPECT_TRUE(rec->drawCalls.empty());
    EXPECT_THROW(batch.Begin(), System::InvalidOperationException);
    EXPECT_THROW(batch.End(), System::NotSupportedException);
}

TEST(SpriteBatchSortModeTest, InvalidNonzeroModeWithEmptyQueueDoesNotSort)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;

    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    SpriteBatch batch(std::move(renderer));

    batch.Begin(static_cast<SpriteSortMode>(5), BlendState::AlphaBlend);
    EXPECT_NO_THROW(batch.End());
}

// -----------------------------------------------------------------------
// DrawString's axis-direction tables are indexed by (int)effects, and
// SpriteEffects is a composable [Flags] enum -- FlipHorizontally|FlipVertically (value 3) is a
// real, reachable value. The pre-fix tables were sized for 3 entries only, an out-of-bounds
// stack read for the combined value. Verified structurally: combined flip must mirror X the same
// way FlipHorizontally alone does, and Y the same way FlipVertically alone does (FNA's own
// axisDirX/axisIsMirroredX[3] == [1]'s values; axisDirY/axisIsMirroredY[3] == [2]'s values) --
// rotation=0 keeps the two axes independent, so this cross-check needs no hand-computed numbers.
// -----------------------------------------------------------------------

namespace
{
    SpriteFont makeSingleGlyphFontWithRenderer(
        const std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>& texRenderer,
        std::optional<SharpRuntime::charcs> defaultCharacter = std::nullopt)
    {
        Texture2D atlas = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);
        std::vector<Rectangle> glyphs   = { Rectangle(0, 0, 8, 12) };
        std::vector<Rectangle> cropping = { Rectangle(0, 0, 8, 12) };
        std::vector<SharpRuntime::charcs> chars = { u'A' };
        std::vector<Microsoft::Xna::Framework::Vector3> kern =
            { Microsoft::Xna::Framework::Vector3(1.0f, 8.0f, 2.0f) };
        return SpriteFont(atlas, glyphs, cropping, chars, /*lineSpacing=*/16, /*spacing=*/0.0f,
                          kern, defaultCharacter);
    }

    std::vector<RecordingSpriteBatchRenderer::DrawCall> drawSingleCharWithEffects(
        const SpriteFont& font, SpriteEffects effects)
    {
        auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
        RecordingSpriteBatchRenderer* rec = renderer.get();
        SpriteBatch batch(std::move(renderer));
        batch.Begin();
        batch.DrawString(font, std::string("A"), Vector2(10.0f, 20.0f), Color::White,
                         0.0f, Vector2::getZeroProperty(), 1.0f, effects, 0.0f);
        batch.End();
        return rec->drawCalls;
    }

    SpriteFont makeUnitGlyphFontWithRenderer(
        const std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>& texRenderer)
    {
        Texture2D atlas = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);
        std::vector<Rectangle> glyphs   = { Rectangle(0, 0, 1, 1) };
        std::vector<Rectangle> cropping = { Rectangle(0, 0, 1, 1) };
        std::vector<SharpRuntime::charcs> chars = { u'A' };
        std::vector<Microsoft::Xna::Framework::Vector3> kern =
            { Microsoft::Xna::Framework::Vector3(0.0f, 1.0f, 0.0f) };
        return SpriteFont(atlas, glyphs, cropping, chars, /*lineSpacing=*/1, /*spacing=*/0.0f,
                          kern, std::nullopt);
    }

    template<typename TAction>
    void expectCharacterArgumentException(TAction&& action)
    {
        try
        {
            action();
            FAIL() << "Expected System::ArgumentException for character";
        }
        catch (const System::ArgumentException& exception)
        {
            EXPECT_EQ(exception.getParamNameProperty(), "character");
        }
        catch (...)
        {
            FAIL() << "Expected System::ArgumentException for character";
        }
    }
}

TEST(SpriteBatchTest, DrawStringUnknownCharWithNoDefaultThrowsArgumentException)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    SpriteBatch batch(std::move(renderer));
    DummyTextureRenderer textureRendererRaw(16, 16);
    auto textureRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &textureRendererRaw, [](auto*) {});
    const SpriteFont font = makeSingleGlyphFontWithRenderer(textureRenderer);

    batch.Begin();
    expectCharacterArgumentException([&]
    {
        batch.DrawString(font, std::string("B"), Vector2::getZeroProperty(), Color::White);
    });
    batch.End();
}

TEST(SpriteBatchTest, DrawStringInvalidContentDefaultThrowsForCharacter)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    SpriteBatch batch(std::move(renderer));
    DummyTextureRenderer textureRendererRaw(16, 16);
    auto textureRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &textureRendererRaw, [](auto*) {});
    const SpriteFont font = makeSingleGlyphFontWithRenderer(textureRenderer, u'?');

    batch.Begin();
    expectCharacterArgumentException([&]
    {
        batch.DrawString(font, std::string("B"), Vector2::getZeroProperty(), Color::White);
    });
    EXPECT_NO_THROW(batch.End());
}

// -----------------------------------------------------------------------
// XNA 4.0 and FNA carry a sprite's destination through the batch as floats
// (FNA's SpriteBatch.PushSprite takes float destinationX/Y/W/H), so a sprite
// drawn at a fractional position lands between pixels and the active sampler
// filters its edges. CNA used to quantise the destination inside SpriteBatch,
// which flattened every fractional sprite onto whole pixels.
// -----------------------------------------------------------------------

// DrawString was left on the quantising path when Draw() was corrected. Measured against a
// live XNA 4.0 build (samples campaign SAMPLE-031): drawing the BloomPostprocess overlay at
// (64.5, 64.5) makes XNA filter each glyph ACROSS the half pixel -- the row through its 'A'
// reads 121, 162, 174, 174, 162, 121 against 255, 255, 255, 255 for a whole-pixel glyph --
// which a renderer can only reproduce if the fractional destination reaches it.
TEST(SpriteBatchSubPixelDestinationTest, DrawStringKeepsItsFractionalPosition)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    const SpriteFont font = makeSingleGlyphFontWithRenderer(texRenderer);

    batch.Begin();
    batch.DrawString(font, std::string("A"), Vector2(10.5f, 20.25f), Color::White);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 1u);
    // The glyph's kerning.X is 1 and its cropping.X is 0, so it sits one pixel right of the
    // draw position -- and keeps the fraction.
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationX, 11.5f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationY, 20.25f);
}

TEST(SpriteBatchSubPixelDestinationTest, DrawStringKeepsAFractionalScale)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    const SpriteFont font = makeSingleGlyphFontWithRenderer(texRenderer);

    batch.Begin();
    batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), 1.5f, SpriteEffects::None, 0.0f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 1u);
    // The glyph is 8x12, so a 1.5 scale is 12x18 -- and 1.5 * 1 for the kerned offset.
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationWidth, 12.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationHeight, 18.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationX, 1.5f);
}

TEST(SpriteBatchSubPixelDestinationTest, VectorPositionDrawKeepsItsFractionalPosition)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);

    batch.Begin();
    batch.Draw(texture, Vector2(12.25f, -9.75f), Color::White);
    batch.Draw(texture, 3.5f, 7.125f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 2u);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationX, 12.25f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationY, -9.75f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationWidth, 16.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationHeight, 16.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[1].destinationX, 3.5f);
    EXPECT_FLOAT_EQ(rec->drawCalls[1].destinationY, 7.125f);
}

TEST(SpriteBatchSubPixelDestinationTest, FractionalScaleKeepsItsFractionalDestinationSize)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);

    batch.Begin();
    batch.Draw(texture, Vector2(1.5f, 2.5f), std::nullopt, Color::White,
               0.0f, Vector2::getZeroProperty(), 0.75f, SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2(1.5f, 2.5f), std::nullopt, Color::White,
               0.0f, Vector2::getZeroProperty(), Vector2(0.25f, 1.75f), SpriteEffects::None, 0.0f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 2u);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationWidth, 12.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationHeight, 12.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[1].destinationWidth, 4.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[1].destinationHeight, 28.0f);
}

TEST(SpriteBatchSubPixelDestinationTest, RectangleDestinationOverloadsStayExactlyOnPixels)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);

    batch.Begin();
    batch.Draw(texture, Rectangle(5, 6, 7, 8), Color::White);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 1u);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationX, 5.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationY, 6.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationWidth, 7.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationHeight, 8.0f);
    EXPECT_EQ(rec->drawCalls[0].destinationRectangle, Rectangle(5, 6, 7, 8));
}

/** A renderer that has not adopted the sub-pixel overload must still be driven correctly. */
namespace
{
    class IntegerOnlySpriteBatchRenderer : public CNA::Internal::Renderers::ISpriteBatchRenderer
    {
    public:
        std::vector<Rectangle> destinations;

        void Begin() override {}
        void End() override {}
        void Draw(const CNA::Internal::Renderers::ITextureRenderer&, float, float) override {}
        void Draw(const CNA::Internal::Renderers::ITextureRenderer&,
                  const Rectangle& destinationRectangle,
                  const Rectangle&,
                  const Color&) override
        {
            destinations.push_back(destinationRectangle);
        }
        void Draw(const CNA::Internal::Renderers::ITextureRenderer&,
                  const Rectangle& destinationRectangle,
                  const Rectangle&,
                  const Color&,
                  float,
                  const Vector2&,
                  SpriteEffects,
                  float) override
        {
            destinations.push_back(destinationRectangle);
        }
    };
}

TEST(SpriteBatchSubPixelDestinationTest, ARendererWithoutTheSubPixelOverloadStillReceivesPixels)
{
    auto renderer = std::make_unique<IntegerOnlySpriteBatchRenderer>();
    IntegerOnlySpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);

    batch.Begin();
    batch.Draw(texture, Vector2(12.75f, -9.75f), Color::White);
    batch.Draw(texture,
               Vector2(std::numeric_limits<float>::max(),
                       -std::numeric_limits<float>::max()),
               Color::White);
    batch.Draw(texture,
               Vector2(std::numeric_limits<float>::quiet_NaN(),
                       std::numeric_limits<float>::infinity()),
               Color::White);
    batch.End();

    ASSERT_EQ(rec->destinations.size(), 3u);
    EXPECT_EQ(rec->destinations[0], Rectangle(12, -9, 16, 16));
    EXPECT_EQ(rec->destinations[1],
              Rectangle(std::numeric_limits<int>::max(),
                        std::numeric_limits<int>::lowest(), 16, 16));
    EXPECT_EQ(rec->destinations[2], Rectangle(0, 0, 16, 16));
}

TEST(SpriteBatchNumericInputTest, DrawXYCarriesTheCompleteFloatDomain)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);

    const float positiveLimit =
        std::nextafter(2147483648.0f, 0.0f);
    const float negativeLimit = -2147483648.0f;
    const float belowNegativeLimit =
        std::nextafter(negativeLimit, -std::numeric_limits<float>::infinity());

    batch.Begin();
    // SOFTWARE-352: Microsoft XNA stores every Single directly in SpriteInfo. Its Draw and End
    // both accept the finite values outside Int32 just as they accept non-finite values.
    batch.Draw(texture, std::numeric_limits<float>::quiet_NaN(), 0.0f);
    batch.Draw(texture, std::numeric_limits<float>::infinity(), 0.0f);
    batch.Draw(texture, 0.0f, -std::numeric_limits<float>::infinity());
    EXPECT_NO_THROW(
        batch.Draw(texture, std::numeric_limits<float>::max(), 0.0f);
    );
    EXPECT_NO_THROW(
        batch.Draw(texture, 2147483648.0f, 0.0f);
    );
    EXPECT_NO_THROW(
        batch.Draw(texture, 0.0f, belowNegativeLimit);
    );

    batch.Draw(texture, positiveLimit, negativeLimit);
    batch.Draw(texture, std::numeric_limits<float>::denorm_min(),
               -std::numeric_limits<float>::denorm_min());
    batch.Draw(texture, 12.75f, -9.75f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 9u);
    // The three non-finite draws arrive first, and arrive unaltered.
    EXPECT_TRUE(std::isnan(rec->drawCalls[0].destinationX));
    EXPECT_TRUE(std::isinf(rec->drawCalls[1].destinationX));
    EXPECT_TRUE(std::isinf(rec->drawCalls[2].destinationY));
    EXPECT_FLOAT_EQ(rec->drawCalls[3].destinationX, std::numeric_limits<float>::max());
    EXPECT_FLOAT_EQ(rec->drawCalls[4].destinationX, 2147483648.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[5].destinationY, belowNegativeLimit);
    EXPECT_EQ(rec->drawCalls[6].destinationRectangle,
              Rectangle(2147483520, -2147483647 - 1, 16, 16));
    EXPECT_EQ(rec->drawCalls[7].destinationRectangle, Rectangle(0, 0, 16, 16));
    EXPECT_EQ(rec->drawCalls[8].destinationRectangle, Rectangle(12, -9, 16, 16));
}

TEST(SpriteBatchNumericInputTest, EveryVectorPositionDrawFamilyCarriesFloatExtremes)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);
    const std::optional<Rectangle> source(Rectangle(2, 3, 8, 6));

    batch.Begin();
    // Non-finite and finite out-of-Int32 positions all reach the renderer unchanged.
    batch.Draw(texture,
               Vector2(std::numeric_limits<float>::quiet_NaN(), 0.0f),
               Color::White);
    batch.Draw(texture,
               Vector2(0.0f, std::numeric_limits<float>::infinity()),
               source, Color::White);
    batch.Draw(texture,
               Vector2(-std::numeric_limits<float>::infinity(), 0.0f),
               source, Color::White, 0.0f, Vector2::getZeroProperty(), 1.0f,
               SpriteEffects::None, 0.0f);
    EXPECT_NO_THROW(
        batch.Draw(texture,
                   Vector2(0.0f, std::numeric_limits<float>::max()),
                   source, Color::White, 0.0f, Vector2::getZeroProperty(), Vector2::getOneProperty(),
                   SpriteEffects::None, 0.0f);
    );
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 4u);
    EXPECT_TRUE(std::isnan(rec->drawCalls[0].destinationX));
    EXPECT_TRUE(std::isinf(rec->drawCalls[1].destinationY));
    EXPECT_TRUE(std::isinf(rec->drawCalls[2].destinationX));
    EXPECT_FLOAT_EQ(rec->drawCalls[3].destinationY, std::numeric_limits<float>::max());
    rec->drawCalls.clear();

    // The same batch remains balanced and reusable after carrying the extreme inputs.
    batch.Begin();
    batch.Draw(texture, Vector2(1.75f, -2.75f), Color::White);
    batch.Draw(texture, Vector2(3.75f, -4.75f), source, Color::White);
    batch.Draw(texture, Vector2(5.75f, -6.75f), source, Color::White,
               0.0f, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2(7.75f, -8.75f), source, Color::White,
               0.0f, Vector2::getZeroProperty(), Vector2::getOneProperty(), SpriteEffects::None, 0.0f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 4u);
    EXPECT_EQ(rec->drawCalls[0].destinationRectangle, Rectangle(1, -2, 16, 16));
    EXPECT_EQ(rec->drawCalls[1].destinationRectangle, Rectangle(3, -4, 8, 6));
    EXPECT_EQ(rec->drawCalls[2].destinationRectangle, Rectangle(5, -6, 8, 6));
    EXPECT_EQ(rec->drawCalls[3].destinationRectangle, Rectangle(7, -8, 8, 6));
}

TEST(SpriteBatchNumericInputTest, ScalarAndVectorScaleCarryTheCompleteFloatDomain)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);
    const std::optional<Rectangle> source(Rectangle(2, 3, 16, 16));

    const float positiveDimensionLimit =
        std::nextafter(2147483648.0f, 0.0f);
    const float scalarPositiveLimit = positiveDimensionLimit / 16.0f;
    const float scalarNegativeLimit = -2147483648.0f / 16.0f;
    const float belowScalarNegativeLimit =
        std::nextafter(scalarNegativeLimit, -std::numeric_limits<float>::infinity());

    batch.Begin();
    // Every Single scale is XNA-valid and reaches the vertex path.
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), std::numeric_limits<float>::quiet_NaN(),
               SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), std::numeric_limits<float>::infinity(),
               SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), -std::numeric_limits<float>::infinity(),
               SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), Vector2(1.0f, std::numeric_limits<float>::quiet_NaN()),
               SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(),
               Vector2(std::numeric_limits<float>::infinity(), 1.0f),
               SpriteEffects::None, 0.0f);
    // float::max() as a scale is finite, but the 16-pixel source multiplies it to infinity.
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), std::numeric_limits<float>::max(),
               SpriteEffects::None, 0.0f);
    EXPECT_NO_THROW(
        batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
                   0.0f, Vector2::getZeroProperty(), Vector2(1.0f, belowScalarNegativeLimit),
                   SpriteEffects::None, 0.0f);
    );

    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), std::numeric_limits<float>::denorm_min(),
               SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), scalarPositiveLimit,
               SpriteEffects::None, 0.0f);
    batch.Draw(texture, Vector2::getZeroProperty(), source, Color::White,
               0.0f, Vector2::getZeroProperty(), scalarNegativeLimit,
               SpriteEffects::None, 0.0f);

    const Color tint(1, 2, 3, 4);
    const Vector2 origin(1.5f, 2.5f);
    batch.Draw(texture, Vector2(10.75f, -20.75f), source, tint,
               0.25f, origin, Vector2(-1.5f, 0.5f),
               SpriteEffects::FlipHorizontally, 0.75f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 11u);
    // The five non-finite scales arrive first, unaltered, followed by both finite extremes.
    EXPECT_TRUE(std::isnan(rec->drawCalls[0].destinationWidth));
    EXPECT_TRUE(std::isinf(rec->drawCalls[1].destinationWidth));
    EXPECT_TRUE(std::isinf(rec->drawCalls[2].destinationWidth));
    EXPECT_TRUE(std::isnan(rec->drawCalls[3].destinationHeight));
    EXPECT_TRUE(std::isinf(rec->drawCalls[4].destinationWidth));
    EXPECT_TRUE(std::isinf(rec->drawCalls[5].destinationWidth));
    EXPECT_FLOAT_EQ(rec->drawCalls[6].destinationHeight,
                    static_cast<float>(16) * belowScalarNegativeLimit);

    EXPECT_EQ(rec->drawCalls[7].destinationRectangle, Rectangle(0, 0, 0, 0));
    EXPECT_EQ(rec->drawCalls[8].destinationRectangle,
              Rectangle(0, 0, 2147483520, 2147483520));
    EXPECT_EQ(rec->drawCalls[9].destinationRectangle,
              Rectangle(0, 0, -2147483647 - 1, -2147483647 - 1));

    const auto& ordinary = rec->drawCalls[10];
    EXPECT_EQ(ordinary.destinationRectangle, Rectangle(10, -20, -24, 8));
    EXPECT_EQ(ordinary.sourceRectangle, source.value());
    EXPECT_EQ(ordinary.color, tint);
    EXPECT_FLOAT_EQ(ordinary.rotation, 0.25f);
    EXPECT_EQ(ordinary.origin, origin);
    EXPECT_EQ(ordinary.effects, SpriteEffects::FlipHorizontally);
    EXPECT_FLOAT_EQ(ordinary.layerDepth, 0.75f);
}

// CABI-38: non-finite values are XNA-valid and reach the vertex path.
//
// This case asserted the opposite until CABI-38 -- that NaN and the infinities were refused with
// ArgumentOutOfRangeException. fixcnacs.md Phase 5 asked for XNA's behaviour, and the decompiled
// XNA SpriteBatch validates nothing at all: no IsNaN, no IsInfinity, no finiteness check anywhere.
// The refusal was a CNA invention.
//
// Accepting them is not enough on its own, so this checks they arrive: the recorder keeps the
// unrounded float destination SpriteBatch actually delivered, and a value that were silently
// clamped or dropped on the way would show up here as a finite number.
TEST(SpriteBatchNumericInputTest, EveryDrawStringFamilyCarriesNonFiniteValuesThrough)
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    SpriteFont font = makeUnitGlyphFontWithRenderer(texRenderer);
    System::Text::StringBuilder builder;
    builder.Append("A");

    batch.Begin();
    batch.DrawString(font, std::string("A"), Vector2(nan, 0.0f), Color::White);
    batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), inf, SpriteEffects::None, 0.0f);
    batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), Vector2(1.0f, -inf), SpriteEffects::None, 0.0f);
    batch.DrawString(font, builder, Vector2(0.0f, inf), Color::White);
    batch.DrawString(font, builder, Vector2::getZeroProperty(), Color::White,
                     nan, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, 0.0f);
    batch.DrawString(font, builder, Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2(inf, 0.0f), Vector2::getOneProperty(), SpriteEffects::None, 0.0f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 6u);
    EXPECT_TRUE(std::isnan(rec->drawCalls[0].destinationX)) << "a NaN position must survive";
    EXPECT_TRUE(std::isinf(rec->drawCalls[1].destinationWidth)) << "an infinite scale must survive";
    EXPECT_TRUE(std::isinf(rec->drawCalls[2].destinationHeight))
        << "a negative infinite scale component must survive";
    EXPECT_TRUE(std::isinf(rec->drawCalls[3].destinationY)) << "an infinite position must survive";
    EXPECT_TRUE(std::isnan(rec->drawCalls[4].rotation)) << "a NaN rotation must survive";
    // An infinite origin rotates into the destination rather than staying in the origin field.
    EXPECT_FALSE(std::isfinite(rec->drawCalls[5].destinationX))
        << "an infinite origin must reach the destination";
}

// SOFTWARE-352: DrawString uses the same unchecked Single-domain SpriteInfo fields as Draw.
TEST(SpriteBatchNumericInputTest, DrawStringCarriesFiniteValuesOutsideInt32)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    SpriteFont font = makeUnitGlyphFontWithRenderer(texRenderer);
    System::Text::StringBuilder builder;
    builder.Append("A");

    batch.Begin();
    EXPECT_NO_THROW(
        batch.DrawString(font, std::string("A"),
                         Vector2(std::numeric_limits<float>::max(), 0.0f),
                         Color::White);
    );
    EXPECT_NO_THROW(
        batch.DrawString(font, builder, Vector2::getZeroProperty(), Color::White,
                         0.0f, Vector2::getZeroProperty(), std::numeric_limits<float>::max(),
                         SpriteEffects::None, 0.0f);
    );
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 2u);
    EXPECT_FLOAT_EQ(rec->drawCalls[0].destinationX, std::numeric_limits<float>::max());
    EXPECT_FLOAT_EQ(rec->drawCalls[1].destinationWidth, std::numeric_limits<float>::max());
    rec->drawCalls.clear();

    // The same batch remains balanced and reusable.
    batch.Begin();
    batch.DrawString(font, std::string("A"), Vector2(10.25f, -4.25f), Color::White);
    batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), std::numeric_limits<float>::denorm_min(),
                     SpriteEffects::None, 0.0f);
    batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), Vector2(-1.5f, 0.5f),
                     SpriteEffects::FlipHorizontally, 0.25f);
    batch.DrawString(font, builder, Vector2(20.25f, 30.25f), Color::White);
    batch.DrawString(font, builder, Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), 1.25f, SpriteEffects::None, 0.5f);
    batch.DrawString(font, builder, Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), Vector2(1.25f, -1.5f),
                     SpriteEffects::FlipVertically, 0.75f);
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 6u);
    EXPECT_EQ(rec->drawCalls[0].destinationRectangle, Rectangle(10, -4, 1, 1));
    EXPECT_EQ(rec->drawCalls[1].destinationRectangle, Rectangle(0, 0, 0, 0));
    // A glyph's destination is no longer quantised inside SpriteBatch (SAMPLE-031), so the
    // two fractional scales here reach the renderer unrounded and the recorder's
    // compatibility rectangle truncates them. The float values are the real contract, so
    // they are asserted alongside.
    EXPECT_FLOAT_EQ(rec->drawCalls[2].destinationWidth, -1.5f);
    EXPECT_FLOAT_EQ(rec->drawCalls[2].destinationHeight, 0.5f);
    EXPECT_EQ(rec->drawCalls[2].destinationRectangle, Rectangle(0, 0, -1, 0));
    EXPECT_EQ(rec->drawCalls[2].effects, SpriteEffects::FlipHorizontally);
    EXPECT_FLOAT_EQ(rec->drawCalls[2].layerDepth, 0.25f);
    EXPECT_EQ(rec->drawCalls[3].destinationRectangle, Rectangle(20, 30, 1, 1));
    EXPECT_EQ(rec->drawCalls[4].destinationRectangle, Rectangle(0, 0, 1, 1));
    EXPECT_FLOAT_EQ(rec->drawCalls[4].layerDepth, 0.5f);
    EXPECT_FLOAT_EQ(rec->drawCalls[5].destinationWidth, 1.25f);
    EXPECT_FLOAT_EQ(rec->drawCalls[5].destinationHeight, -1.5f);
    EXPECT_EQ(rec->drawCalls[5].destinationRectangle, Rectangle(0, 0, 1, -1));
    EXPECT_EQ(rec->drawCalls[5].effects, SpriteEffects::FlipVertically);
    EXPECT_FLOAT_EQ(rec->drawCalls[5].layerDepth, 0.75f);
}

// Microsoft XNA's depth comparer returns equality whenever either input is NaN, then passes that
// comparer to .NET Framework 4's Array.Sort<int>. Reproducing the framework quicksort explicitly
// is defined in C++ even though passing this non-transitive comparison to std::sort would not be.
TEST(SpriteBatchNumericInputTest, NonFiniteLayerDepthsMatchXnaArraySort)
{
    using Microsoft::Xna::Framework::Graphics::BlendState;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    for (const SpriteSortMode mode : {SpriteSortMode::BackToFront, SpriteSortMode::FrontToBack})
    {
        DummyTextureRenderer texRendererRaw(16, 16);
        auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
            &texRendererRaw, [](auto*) {});
        Texture2D texture = Texture2D::CreateWithRendererForTests(16, 16, texRenderer);

        {
            auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
            RecordingSpriteBatchRenderer* rec = renderer.get();
            SpriteBatch batch(std::move(renderer));

            batch.Begin(mode, BlendState::AlphaBlend);
            batch.Draw(texture, Vector2(0.0f, 0.0f), std::nullopt, Color::White,
                       0.0f, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, 0.0f);
            batch.Draw(texture, Vector2(1.0f, 0.0f), std::nullopt, Color::White,
                       0.0f, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, nan);
            batch.Draw(texture, Vector2(2.0f, 0.0f), std::nullopt, Color::White,
                       0.0f, Vector2::getZeroProperty(), 1.0f, SpriteEffects::None, 1.0f);
            batch.End();

            ASSERT_EQ(rec->drawCalls.size(), 3u);
            if (mode == SpriteSortMode::FrontToBack)
            {
                EXPECT_EQ(rec->drawCalls[0].destinationRectangle.X, 2);
                EXPECT_EQ(rec->drawCalls[1].destinationRectangle.X, 1);
                EXPECT_EQ(rec->drawCalls[2].destinationRectangle.X, 0);
            }
            else
            {
                EXPECT_EQ(rec->drawCalls[0].destinationRectangle.X, 0);
                EXPECT_EQ(rec->drawCalls[1].destinationRectangle.X, 1);
                EXPECT_EQ(rec->drawCalls[2].destinationRectangle.X, 2);
            }
        }

        {
            auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
            RecordingSpriteBatchRenderer* rec = renderer.get();
            SpriteBatch batch(std::move(renderer));

            constexpr int kCount = 64;
            batch.Begin(mode, BlendState::AlphaBlend);
            for (int index = 0; index < kCount; ++index)
            {
                const float depth = (index % 4 == 0) ? nan
                                  : (index % 4 == 1) ? -inf
                                  : (index % 4 == 2) ? inf
                                                     : static_cast<float>(index) / kCount;
                batch.Draw(texture, Vector2(static_cast<float>(index), 0.0f), std::nullopt,
                           Color::White, 0.0f, Vector2::getZeroProperty(), 1.0f,
                           SpriteEffects::None, depth);
            }
            batch.End();

            ASSERT_EQ(rec->drawCalls.size(), static_cast<std::size_t>(kCount));
            std::uint64_t orderHash = UINT64_C(1469598103934665603);
            for (const auto& call : rec->drawCalls)
            {
                orderHash = orderHash * UINT64_C(1099511628211)
                          + static_cast<std::uint64_t>(call.destinationRectangle.X);
            }
            const std::uint64_t expected = mode == SpriteSortMode::FrontToBack
                ? UINT64_C(0x692c1bd1416b6e1f)
                : UINT64_C(0xba5f51bfe446e58d);
            EXPECT_EQ(orderHash, expected);
        }
    }
}

TEST(SpriteBatchNumericInputTest, DrawStringCarriesValuesAcrossFormerInt32Boundaries)
{
    auto renderer = std::make_unique<RecordingSpriteBatchRenderer>();
    RecordingSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    SpriteFont font = makeUnitGlyphFontWithRenderer(texRenderer);

    const float positiveLimit = std::nextafter(2147483648.0f, 0.0f);
    const float negativeLimit = -2147483648.0f;
    const float belowNegativeLimit =
        std::nextafter(negativeLimit, -std::numeric_limits<float>::infinity());

    batch.Begin();
    batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), positiveLimit,
                     SpriteEffects::None, 0.0f);
    batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                     0.0f, Vector2::getZeroProperty(), negativeLimit,
                     SpriteEffects::None, 0.0f);
    EXPECT_NO_THROW(
        batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                         0.0f, Vector2::getZeroProperty(), 2147483648.0f,
                         SpriteEffects::None, 0.0f);
    );
    EXPECT_NO_THROW(
        batch.DrawString(font, std::string("A"), Vector2::getZeroProperty(), Color::White,
                         0.0f, Vector2::getZeroProperty(), belowNegativeLimit,
                         SpriteEffects::None, 0.0f);
    );
    batch.End();

    ASSERT_EQ(rec->drawCalls.size(), 4u);
    EXPECT_EQ(rec->drawCalls[0].destinationRectangle,
              Rectangle(0, 0, 2147483520, 2147483520));
    EXPECT_EQ(rec->drawCalls[1].destinationRectangle,
              Rectangle(0, 0, -2147483647 - 1, -2147483647 - 1));
    EXPECT_FLOAT_EQ(rec->drawCalls[2].destinationWidth, 2147483648.0f);
    EXPECT_FLOAT_EQ(rec->drawCalls[3].destinationWidth, belowNegativeLimit);
}

TEST(SpriteBatchDrawStringSpriteEffectsTest, CombinedFlipMirrorsXLikeHorizontalAlone)
{
    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    SpriteFont font = makeSingleGlyphFontWithRenderer(texRenderer);

    auto horiz = drawSingleCharWithEffects(font, SpriteEffects::FlipHorizontally);
    auto both  = drawSingleCharWithEffects(
        font, SpriteEffects::FlipHorizontally | SpriteEffects::FlipVertically);

    ASSERT_EQ(horiz.size(), 1u);
    ASSERT_EQ(both.size(), 1u);
    EXPECT_EQ(both[0].destinationRectangle.X, horiz[0].destinationRectangle.X);
}

TEST(SpriteBatchDrawStringSpriteEffectsTest, CombinedFlipMirrorsYLikeVerticalAlone)
{
    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    SpriteFont font = makeSingleGlyphFontWithRenderer(texRenderer);

    auto vert = drawSingleCharWithEffects(font, SpriteEffects::FlipVertically);
    auto both = drawSingleCharWithEffects(
        font, SpriteEffects::FlipHorizontally | SpriteEffects::FlipVertically);

    ASSERT_EQ(vert.size(), 1u);
    ASSERT_EQ(both.size(), 1u);
    EXPECT_EQ(both[0].destinationRectangle.Y, vert[0].destinationRectangle.Y);
}

TEST(SpriteBatchDrawStringSpriteEffectsTest, CombinedFlipDiffersFromNone)
{
    // Sanity check that the combined value actually changes placement relative to None --
    // guards against a fix that merely avoids the OOB read without applying real flip math.
    DummyTextureRenderer texRendererRaw(16, 16);
    auto texRenderer = std::shared_ptr<CNA::Internal::Renderers::ITextureRenderer>(
        &texRendererRaw, [](auto*) {});
    SpriteFont font = makeSingleGlyphFontWithRenderer(texRenderer);

    auto none = drawSingleCharWithEffects(font, SpriteEffects::None);
    auto both = drawSingleCharWithEffects(
        font, SpriteEffects::FlipHorizontally | SpriteEffects::FlipVertically);

    ASSERT_EQ(none.size(), 1u);
    ASSERT_EQ(both.size(), 1u);
    EXPECT_NE(both[0].destinationRectangle.X, none[0].destinationRectangle.X);
    EXPECT_NE(both[0].destinationRectangle.Y, none[0].destinationRectangle.Y);
}

// -----------------------------------------------------------------------
// SpriteEffects flag operators (matches GestureType's established convention)
// -----------------------------------------------------------------------

TEST(SpriteEffectsOperatorsTest, OrCombinesFlags)
{
    const SpriteEffects combined = SpriteEffects::FlipHorizontally | SpriteEffects::FlipVertically;
    EXPECT_EQ(static_cast<int>(combined), 3);
}

TEST(SpriteEffectsOperatorsTest, AndMasksFlags)
{
    const SpriteEffects combined = SpriteEffects::FlipHorizontally | SpriteEffects::FlipVertically;
    EXPECT_EQ(combined & SpriteEffects::FlipHorizontally, SpriteEffects::FlipHorizontally);
    EXPECT_EQ(combined & SpriteEffects::FlipVertically, SpriteEffects::FlipVertically);
    EXPECT_EQ(SpriteEffects::FlipHorizontally & SpriteEffects::FlipVertically, SpriteEffects::None);
}

TEST(SpriteEffectsOperatorsTest, OrAssignCombinesInPlace)
{
    SpriteEffects effects = SpriteEffects::FlipHorizontally;
    effects |= SpriteEffects::FlipVertically;
    EXPECT_EQ(static_cast<int>(effects), 3);
}

TEST(SpriteEffectsOperatorsTest, AndAssignMasksInPlace)
{
    SpriteEffects effects = SpriteEffects::FlipHorizontally | SpriteEffects::FlipVertically;
    effects &= SpriteEffects::FlipHorizontally;
    EXPECT_EQ(effects, SpriteEffects::FlipHorizontally);
}


using Microsoft::Xna::Framework::Graphics::BlendState;
using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
using Microsoft::Xna::Framework::Graphics::SurfaceFormat;

// -----------------------------------------------------------------------
// A texture belongs to the GraphicsDevice that created it. Drawing one through another device's
// SpriteBatch has to be refused at Draw(), before the sprite is queued -- not at the renderer seam.
// A renderer-side refusal is reached from flushBatch(), i.e. from inside End(), which leaves
// `begun` true AND the offending sprite in the queue: the next End() refuses it again and the
// SpriteBatch is unusable for good. On a renderer whose image handles are per-context the same
// mistake is worse than a lost draw: a foreign texture can name a valid but different image, so an
// unchecked draw silently paints the wrong picture.
// -----------------------------------------------------------------------

TEST(SpriteBatchCrossDeviceTest, ImmediateRefusesATextureFromAnotherDeviceAndStaysUsable)
{
    GraphicsDevice owning;
    GraphicsDevice other;
    Texture2D foreign(owning, 4, 4, false, SurfaceFormat::Color);
    Texture2D own(other, 4, 4, false, SurfaceFormat::Color);

    SpriteBatch batch(other);
    batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);
    EXPECT_THROW(batch.Draw(foreign, Vector2(0.0f, 0.0f), Color::White),
                 System::InvalidOperationException);
    // The batch is still open and still works: the refusal happened before anything was queued.
    EXPECT_NO_THROW(batch.Draw(own, Vector2(0.0f, 0.0f), Color::White));
    EXPECT_NO_THROW(batch.End());
    // And it can be begun again, which a wedged batch could not.
    EXPECT_NO_THROW(batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend));
    EXPECT_NO_THROW(batch.End());
}

TEST(SpriteBatchCrossDeviceTest, DeferredRefusesAtDrawRatherThanWedgingTheBatchAtEnd)
{
    GraphicsDevice owning;
    GraphicsDevice other;
    Texture2D foreign(owning, 4, 4, false, SurfaceFormat::Color);
    Texture2D own(other, 4, 4, false, SurfaceFormat::Color);

    SpriteBatch batch(other);
    batch.Begin(SpriteSortMode::Deferred, BlendState::AlphaBlend);
    EXPECT_THROW(batch.Draw(foreign, Vector2(0.0f, 0.0f), Color::White),
                 System::InvalidOperationException);
    EXPECT_NO_THROW(batch.Draw(own, Vector2(0.0f, 0.0f), Color::White));
    // The decisive one: End() must not rediscover the refused sprite, because it was never queued.
    EXPECT_NO_THROW(batch.End());
    EXPECT_NO_THROW(batch.Begin(SpriteSortMode::Deferred, BlendState::AlphaBlend));
    EXPECT_NO_THROW(batch.End());
}

TEST(SpriteBatchCrossDeviceTest, ATextureFromTheSameDeviceIsUnaffected)
{
    GraphicsDevice device;
    Texture2D texture(device, 4, 4, false, SurfaceFormat::Color);
    SpriteBatch batch(device);
    batch.Begin(SpriteSortMode::Deferred, BlendState::AlphaBlend);
    EXPECT_NO_THROW(batch.Draw(texture, Vector2(0.0f, 0.0f), Color::White));
    EXPECT_NO_THROW(batch.End());
}

// ---------------------------------------------------------------------------------------------
// SDLGPU-119: a deferred batch keeps its texture renderers alive across the renderer's End().
//
// The finding this pins was stated against the SDLGPU renderer, whose compiled-effect SpriteBatch
// path holds a SECOND queue (`SdlGpuSpriteBatchRenderer::PendingSpriteEXT`) between Draw and End.
// That queue owns the native GPU texture through `SdlGpuSampledTextureEXT::keepAlive`, but its
// `texture` field is a BARE, NON-OWNING `const ITextureRenderer*`, and
// `FlushPendingCompiledSpritesEXT` DEREFERENCES it -- `QueueSprite(*sprite.texture, ...)` -- from
// inside `renderer_->End()`. The worry was that destroying the public `Texture2D` after `Draw` and
// before `End` would leave that pointer dangling.
//
// It does not, and the reason is here rather than in the renderer: `pushSprite` takes a real
// `shared_ptr<ITextureRenderer>` copy at Draw time, and `End()` releases the queue only AFTER
// `renderer_->End()` has returned. So the renderer's bare pointer is covered for exactly as long
// as it can be dereferenced.
//
// That is a CROSS-MODULE invariant: the guarantee lives in the graphics module and the code that
// depends on it lives in each renderer. Nothing enforced it, so reordering these three lines in
// `End()` would silently reintroduce the use-after-free in every deferred renderer at once. These
// tests are what would fail.
namespace
{
    /// An `ITextureRenderer` that reports its own destruction through a flag that outlives it.
    /// A deferred renderer shaped like the one the finding is about.
    ///
    /// `SdlGpuSpriteBatchRenderer::PendingSpriteEXT` stores a bare, non-owning
    /// `const ITextureRenderer*` at Draw time and `FlushPendingCompiledSpritesEXT` dereferences it
    /// from inside `End()`. Every whole-frame-deferred renderer in this project has that shape.
    /// The recording double does NOT -- it copies what it needs at Draw and never looks again --
    /// so it cannot observe this contract at all, which is why the first version of these tests
    /// passed with the defect injected.
    class DeferringSpriteBatchRenderer final
        : public CNA::Internal::Renderers::ISpriteBatchRenderer
    {
    public:
        explicit DeferringSpriteBatchRenderer(std::shared_ptr<bool> textureDestroyed)
            : textureDestroyed_(std::move(textureDestroyed))
        {
        }

        void Begin() override {}

        /// Mirrors the real renderer's rule: a compiled-effect batch queues only when NOT
        /// immediate (`SdlGpuSpriteBatchRenderer::Draw`'s `if (!immediateMode_)`). Without this
        /// the double queues in Immediate mode too, which no renderer does, and the Immediate
        /// test then fails against a fault the double invented rather than one CNA has.
        void SetImmediateMode(bool immediate) override { immediate_ = immediate; }

        void Draw(const CNA::Internal::Renderers::ITextureRenderer& texture, float, float) override
        {
            Record(texture);
        }

        void Draw(const CNA::Internal::Renderers::ITextureRenderer& texture, const Rectangle&,
                  const Rectangle&, const Color&) override
        {
            Record(texture);
        }

        void Draw(const CNA::Internal::Renderers::ITextureRenderer& texture, const Rectangle&,
                  const Rectangle&, const Color&, float, const Vector2&,
                  Microsoft::Xna::Framework::Graphics::SpriteEffects, float) override
        {
            Record(texture);
        }

        void End() override
        {
            // The replay. Whether the pointers are still valid HERE is the whole contract.
            sawDanglingTexture = *textureDestroyed_ && !pending_.empty();
            for (const CNA::Internal::Renderers::ITextureRenderer* texture : pending_)
            {
                // Only read it when it is provably alive: the point is to REPORT the dangling
                // pointer, not to dereference one and make the test itself the crash.
                widths.push_back(sawDanglingTexture ? -1 : texture->GetWidth());
            }
            pending_.clear();
            ++endCount;
        }

        bool sawDanglingTexture = false;
        int endCount = 0;
        std::vector<int> widths;

    private:
        void Record(const CNA::Internal::Renderers::ITextureRenderer& texture)
        {
            if (immediate_)
            {
                // Immediate: consumed inside SpriteBatch::Draw, while the caller's own wrapper is
                // still alive. Nothing is retained and nothing can dangle.
                widths.push_back(texture.GetWidth());
                return;
            }
            pending_.push_back(&texture);
        }

        std::vector<const CNA::Internal::Renderers::ITextureRenderer*> pending_;
        std::shared_ptr<bool> textureDestroyed_;
        bool immediate_ = false;
    };

    class LifetimeProbeTextureRenderer final : public CNA::Internal::Renderers::ITextureRenderer
    {
    public:
        explicit LifetimeProbeTextureRenderer(std::shared_ptr<bool> destroyed)
            : destroyed_(std::move(destroyed))
        {
        }

        ~LifetimeProbeTextureRenderer() override { *destroyed_ = true; }

        int GetWidth() const override { return 16; }
        int GetHeight() const override { return 16; }

    private:
        std::shared_ptr<bool> destroyed_;
    };
}  // namespace

TEST(SpriteBatchTextureLifetimeTest, ADeferredBatchOutlivesTheTextureWrapperItWasDrawnWith)
{
    auto destroyed = std::make_shared<bool>(false);
    auto renderer = std::make_unique<DeferringSpriteBatchRenderer>(destroyed);
    DeferringSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    {
        auto probe = std::make_shared<LifetimeProbeTextureRenderer>(destroyed);
        std::optional<Texture2D> texture =
            Texture2D::CreateWithRendererForTests(16, 16, probe);
        // The wrapper is now the ONLY owner, so destroying it really would free the renderer if
        // nothing downstream had taken a reference. Without this the test would pass on a leak.
        probe.reset();

        batch.Begin(SpriteSortMode::Deferred, BlendState::AlphaBlend);
        batch.Draw(*texture, Rectangle(0, 0, 16, 16), Rectangle(0, 0, 16, 16), Color::White);
        texture.reset();
    }

    batch.End();

    // The claim, in one assertion: when the deferred renderer replayed its queue, the texture
    // renderer those bare pointers address was still alive.
    EXPECT_FALSE(rec->sawDanglingTexture)
        << "the ITextureRenderer was freed before the renderer's End() replayed the sprites that "
           "point at it -- a renderer holding a bare pointer there is reading freed memory";
    EXPECT_EQ(rec->endCount, 1);
    ASSERT_EQ(rec->widths.size(), 1u);
    EXPECT_EQ(rec->widths[0], 16) << "the replay did not read the live texture";

    // ...and the retention is SCOPED, not a leak: the batch drops its reference once End has
    // returned. A test that only checked the lines above would pass just as well if SpriteBatch
    // never released anything at all.
    EXPECT_TRUE(*destroyed)
        << "the batch still holds the texture renderer after End(); the retention is meant to "
           "last exactly as long as the renderer's own End() call";
}

TEST(SpriteBatchTextureLifetimeTest, EverySortedModeRetainsItTooBecauseTheyAllFlushFromEnd)
{
    // Deferred is not a special case. Every non-Immediate mode queues and flushes from End(), and
    // SpriteSortMode::Texture additionally COMPARES the stored pointers while sorting, which is
    // undefined behaviour on a freed pointer even before anything dereferences it.
    for (const SpriteSortMode mode : {SpriteSortMode::Texture,
                                      SpriteSortMode::BackToFront,
                                      SpriteSortMode::FrontToBack})
    {
        auto destroyed = std::make_shared<bool>(false);
        auto renderer = std::make_unique<DeferringSpriteBatchRenderer>(destroyed);
        DeferringSpriteBatchRenderer* rec = renderer.get();
        SpriteBatch batch(std::move(renderer));

        {
            auto probe = std::make_shared<LifetimeProbeTextureRenderer>(destroyed);
            std::optional<Texture2D> texture =
                Texture2D::CreateWithRendererForTests(16, 16, probe);
            probe.reset();

            batch.Begin(mode, BlendState::AlphaBlend);
            batch.Draw(*texture, Rectangle(0, 0, 16, 16), Rectangle(0, 0, 16, 16), Color::White);
            texture.reset();
        }
        batch.End();

        EXPECT_FALSE(rec->sawDanglingTexture) << "sort mode " << static_cast<int>(mode);
        ASSERT_EQ(rec->widths.size(), 1u) << "sort mode " << static_cast<int>(mode);
        EXPECT_EQ(rec->widths[0], 16) << "sort mode " << static_cast<int>(mode);
        EXPECT_TRUE(*destroyed) << "sort mode " << static_cast<int>(mode);
    }
}

TEST(SpriteBatchTextureLifetimeTest, ImmediateModeNeedsNoRetentionBecauseItDispatchesInsideDraw)
{
    // The other half of the contract, and the reason the SDLGPU renderer fills its second queue
    // only when `!immediateMode_`: in Immediate mode the renderer's Draw runs inside
    // SpriteBatch::Draw, while the caller's own Texture2D is necessarily still alive. There is no
    // window between Draw and End for a wrapper to be destroyed in.
    auto destroyed = std::make_shared<bool>(false);
    auto renderer = std::make_unique<DeferringSpriteBatchRenderer>(destroyed);
    DeferringSpriteBatchRenderer* rec = renderer.get();
    SpriteBatch batch(std::move(renderer));

    {
        auto probe = std::make_shared<LifetimeProbeTextureRenderer>(destroyed);
        std::optional<Texture2D> texture =
            Texture2D::CreateWithRendererForTests(16, 16, probe);
        probe.reset();

        batch.Begin(SpriteSortMode::Immediate, BlendState::AlphaBlend);
        batch.Draw(*texture, Rectangle(0, 0, 16, 16), Rectangle(0, 0, 16, 16), Color::White);
        EXPECT_FALSE(*destroyed);
        texture.reset();
    }
    batch.End();
    EXPECT_FALSE(rec->sawDanglingTexture);
    ASSERT_EQ(rec->widths.size(), 1u)
        << "Immediate did not dispatch inside Draw, so the renderer's own "
           "not-immediate-only queueing rule rests on a false premise";
}
