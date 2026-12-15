// SPDX-License-Identifier: MS-PL
//
// FX-061/FX-071: the SDLGPU compiled-effect runtime and its draw route.
//
// SupportsCompiledEffects() reports true (FX-071 is done: ordinary 3D draws and SpriteBatch both
// draw with a compiled pass, verified by RendersTheAppliedPassesExpectedPixelsIntoARenderTarget
// below and by SharedBackendConformanceContract). Most tests here still go through
// CNA::Internal::Renderers::SdlGpu::SdlGpuRenderer::CreateCompiledEffect directly rather than the
// public Effect class -- that predates the draw route and stays useful as a lower-level check of
// the runtime itself (reflection, state translation, parameter/texture validation, clone
// independence) independent of whatever draws it.
//
// What this proves that the existence-gate probes do not: the runtime honours CNA's own contract
// -- reflection matching the source, technique and pass selection, parameter and texture
// validation, render and sampler state translation, clone independence -- against the same
// committed fixtures the FNA3D backend uses.

#if defined(CNA_SDLGPU_COMPILED_EFFECTS)

#include "CNA/Internal/Renderers/SdlGpu/SdlGpuCompiledEffect.hpp"
#include "CNA/Internal/Renderers/SdlGpu/SdlGpuCompiledEffectVertexLayout.hpp"
#include "CNA/Internal/Renderers/SdlGpu/SdlGpuRenderer.hpp"
#include "CNA/RendererCapabilityProfile.hpp"
#include "CNA/TestSupport/TestPaths.hpp"
#include "CNA/TestSupport/CompiledEffectConformance.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTarget2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteBatch.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexDeclaration.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexElement.hpp"
#include "Microsoft/Xna/Framework/Matrix.hpp"
#include "System/ArgumentOutOfRangeException.hpp"
#include "System/NotSupportedException.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace
{
    using namespace Microsoft::Xna::Framework::Graphics;
    using CNA::Internal::Renderers::CompiledEffectDeviceState;
    using CNA::Internal::Renderers::CompiledEffectPassStateChanges;
    using CNA::Internal::Renderers::ICompiledEffectRuntime;
    using CNA::Internal::Renderers::SdlGpu::SdlGpuRenderer;

    /// Reads a committed fixture. They live with the FNA3D renderer, which owns their provenance.
    std::vector<std::uint8_t> LoadEffect(const std::string& name)
    {
        const std::filesystem::path path = CNA::TestSupport::CompiledEffectDirectory() / name;
        std::ifstream input(path, std::ios::binary);
        if (!input) return {};
        return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    }

    SdlGpuRenderer* RendererOf(GraphicsDevice& device)
    {
        return dynamic_cast<SdlGpuRenderer*>(&device.GetRenderer());
    }

    /// The skip reason of a test about SDLGPU's own runtime when another renderer backs the
    /// device -- which a multi-renderer build does whenever CNA_GRAPHICS_RENDERER selects one.
    /// Once SDLGPU is active, a missing runtime is a failure again, not a skip.
    std::string NotSdlGpu(const GraphicsDevice& device)
    {
        return "needs the SDLGPU renderer; the active renderer is " +
               std::string(device.GetGraphicsRendererName());
    }

    std::unique_ptr<ICompiledEffectRuntime> CreateRuntime(GraphicsDevice& device,
                                                          const std::string& name)
    {
        SdlGpuRenderer* renderer = RendererOf(device);
        if (renderer == nullptr) return nullptr;
        const std::vector<std::uint8_t> bytes = LoadEffect(name);
        if (bytes.empty()) return nullptr;
        return renderer->CreateCompiledEffect(bytes.data(), bytes.size());
    }
}

TEST(SdlGpuCompiledEffectTest, TheCapabilityIsTrueNowThatDrawsExecuteTheEffect)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr)
        GTEST_SKIP() << "this build did not select the SDLGPU renderer";
    // FX-071: ordinary 3D draws and SpriteBatch both draw with a compiled pass now
    // (RendersTheAppliedPassesExpectedPixelsIntoARenderTarget, DrawsASpriteWithACompiledEffect),
    // verified by a real golden-pixel readback and the FX-060 shared conformance contract
    // (SharedBackendConformanceContract) -- so this capability no longer means "will silently
    // render with a stock shader instead".
    EXPECT_TRUE(device.SupportsCapability(CNA::GraphicsCapability::CompiledEffects));
}

TEST(SdlGpuCompiledEffectTest, ReflectionMatchesTheConformanceSource)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";

    const auto& description = runtime->GetDescription();
    // CnaConformanceEffect.fx declares Gain, Tint, Transform, Weights, Lighting, FxTexture and
    // FxSampler, then two techniques whose passes are P0/StatePass and P1. Six parameters, not
    // seven: a sampler is not a reflected parameter, which is FNA's own answer for this binary
    // (tests/fixtures/compiled-effects/fna-effect-reflection.json lists exactly these six).
    EXPECT_EQ(description.parameters.size(), 6u);
    EXPECT_EQ(description.parameters.front().name, "Gain");
    EXPECT_EQ(description.parameters.back().name, "FxTexture");
    ASSERT_EQ(description.techniques.size(), 2u);
    EXPECT_EQ(description.techniques[0].name, "FirstTechnique");
    ASSERT_EQ(description.techniques[0].passes.size(), 2u);
    EXPECT_EQ(description.techniques[0].passes[0].name, "P0");
    EXPECT_EQ(description.techniques[0].passes[1].name, "StatePass");
    EXPECT_EQ(description.techniques[1].name, "SecondTechnique");
    ASSERT_EQ(description.techniques[1].passes.size(), 1u);
    EXPECT_EQ(description.techniques[1].passes[0].name, "P1");
}

TEST(SdlGpuCompiledEffectTest, StatePassPublishesTheStatesItsSourceAssigns)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";

    const BlendState blend = BlendState::Opaque;
    const DepthStencilState depth = DepthStencilState::Default;
    const RasterizerState raster = RasterizerState::CullCounterClockwise;
    CompiledEffectDeviceState deviceState;
    deviceState.blend = &blend;
    deviceState.depthStencil = &depth;
    deviceState.rasterizer = &raster;

    // StatePass is the second pass of the first technique and is the one that assigns states.
    runtime->SetTechnique(0);
    CompiledEffectPassStateChanges changes;
    runtime->ApplyPass(1, deviceState, changes);

    ASSERT_TRUE(changes.blendChanged);
    EXPECT_EQ(changes.blend.getColorSourceBlendProperty(), Blend::SourceAlpha);
    EXPECT_EQ(changes.blend.getColorDestinationBlendProperty(), Blend::InverseSourceAlpha);
    ASSERT_TRUE(changes.depthStencilChanged);
    EXPECT_FALSE(changes.depthStencil.getDepthBufferEnableProperty());
    EXPECT_FALSE(changes.depthStencil.getDepthBufferWriteEnableProperty());
    ASSERT_TRUE(changes.rasterizerChanged);
    EXPECT_EQ(changes.rasterizer.getCullModeProperty(), CullMode::None);
}

TEST(SdlGpuCompiledEffectTest, APassThatAssignsNoStateLeavesTheGamesSelectionAlone)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";

    const BlendState blend = BlendState::Opaque;
    const DepthStencilState depth = DepthStencilState::Default;
    const RasterizerState raster = RasterizerState::CullCounterClockwise;
    CompiledEffectDeviceState deviceState;
    deviceState.blend = &blend;
    deviceState.depthStencil = &depth;
    deviceState.rasterizer = &raster;

    runtime->SetTechnique(0);
    CompiledEffectPassStateChanges changes;
    runtime->ApplyPass(0, deviceState, changes);  // P0 assigns only shaders

    EXPECT_FALSE(changes.blendChanged);
    EXPECT_FALSE(changes.depthStencilChanged);
    EXPECT_FALSE(changes.rasterizerChanged);
}

TEST(SdlGpuCompiledEffectTest, EachPassBindsItsOwnShaderPair)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);

    MOJOSHADER_sdlShaderData* vertex = nullptr;
    MOJOSHADER_sdlShaderData* pixel = nullptr;
    sdlGpuEffect->GetBoundShadersEXT(vertex, pixel);
    // This is what a compiled-effect draw route will need. Without it the pass would have nothing
    // to render with, so a null pair is a real failure rather than a missing feature.
    EXPECT_NE(vertex, nullptr);
    EXPECT_NE(pixel, nullptr);
}

TEST(SdlGpuCompiledEffectTest, OutOfRangeTechniqueAndPassAreRejected)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";

    EXPECT_THROW(runtime->SetTechnique(99), std::out_of_range);
    runtime->SetTechnique(1);
    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    EXPECT_THROW(runtime->ApplyPass(5, deviceState, changes), std::out_of_range);
}

TEST(SdlGpuCompiledEffectTest, ParameterWritesAreBoundedAndTypeChecked)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";

    const float tooMuch[64] = {};
    EXPECT_THROW(runtime->SetParameterValue(0, tooMuch, sizeof(tooMuch)), std::invalid_argument);
    EXPECT_THROW(runtime->SetParameterValue(999, tooMuch, 4), std::out_of_range);

    Texture2D white = Texture2D::CreateFromPixels(
        device, 1, 1, std::vector<std::uint8_t>{255, 255, 255, 255});
    EXPECT_THROW(runtime->SetParameterTexture(999, &white), std::out_of_range);
    // Parameter 0 is the scalar Gain, not a texture.
    EXPECT_THROW(runtime->SetParameterTexture(0, &white), std::invalid_argument);
}

TEST(SdlGpuCompiledEffectTest, MalformedBytecodeIsRejected)
{
    GraphicsDevice device;
    SdlGpuRenderer* renderer = RendererOf(device);
    if (renderer == nullptr) GTEST_SKIP() << "this build did not select the SDLGPU renderer";

    const std::vector<std::uint8_t> garbage(512, 0xAB);
    EXPECT_ANY_THROW(renderer->CreateCompiledEffect(garbage.data(), garbage.size()));
    EXPECT_THROW(renderer->CreateCompiledEffect(nullptr, 0), std::invalid_argument);
}

TEST(SdlGpuCompiledEffectTest, CloneCarriesItsOwnValuesAndSurvivesTheSource)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";

    runtime->SetTechnique(1);
    auto clone = runtime->Clone();
    ASSERT_NE(clone, nullptr);
    EXPECT_EQ(clone->GetDescription().techniques.size(),
              runtime->GetDescription().techniques.size());

    // Destroying the source first is the ordering a shared-ownership mistake would surface in.
    runtime.reset();
    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    EXPECT_NO_THROW(clone->ApplyPass(0, deviceState, changes));
}

TEST(SdlGpuCompiledEffectTest, RuntimeCanBeDestroyedAfterItsGraphicsDevice)
{
    std::unique_ptr<ICompiledEffectRuntime> runtime;
    std::unique_ptr<ICompiledEffectRuntime> clone;
    CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect* concrete = nullptr;
    CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect* concreteClone = nullptr;
    {
        GraphicsDevice device;
        if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
        runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
        ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";
        clone = runtime->Clone();
        ASSERT_NE(clone, nullptr);
        concrete = dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(
            runtime.get());
        concreteClone = dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(
            clone.get());
        ASSERT_NE(concrete, nullptr);
        ASSERT_NE(concreteClone, nullptr);
        EXPECT_FALSE(concrete->IsDetachedFromRendererEXT());
        EXPECT_FALSE(concreteClone->IsDetachedFromRendererEXT());
    }

    ASSERT_NE(concrete, nullptr);
    ASSERT_NE(concreteClone, nullptr);
    EXPECT_TRUE(concrete->IsDetachedFromRendererEXT());
    EXPECT_TRUE(concreteClone->IsDetachedFromRendererEXT());
    EXPECT_NO_THROW(clone.reset());
    EXPECT_NO_THROW(runtime.reset());
}

// ---- FX-071: vertex-attribute builder and uniform snapshot capture ------------------

TEST(SdlGpuCompiledEffectVertexLayoutTest, EveryFormatAndUsageMapsToADistinctNativeValue)
{
    using CNA::Internal::Renderers::SdlGpu::ToMojoShaderUsage;
    using CNA::Internal::Renderers::SdlGpu::ToSdlGpuVertexElementFormat;

    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Single), SDL_GPU_VERTEXELEMENTFORMAT_FLOAT);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Vector2), SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Vector3), SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Vector4), SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Color), SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Byte4), SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Short2), SDL_GPU_VERTEXELEMENTFORMAT_SHORT2);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::Short4), SDL_GPU_VERTEXELEMENTFORMAT_SHORT4);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::NormalizedShort2), SDL_GPU_VERTEXELEMENTFORMAT_SHORT2_NORM);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::NormalizedShort4), SDL_GPU_VERTEXELEMENTFORMAT_SHORT4_NORM);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::HalfVector2), SDL_GPU_VERTEXELEMENTFORMAT_HALF2);
    EXPECT_EQ(ToSdlGpuVertexElementFormat(VertexElementFormat::HalfVector4), SDL_GPU_VERTEXELEMENTFORMAT_HALF4);
    EXPECT_THROW((void) ToSdlGpuVertexElementFormat(static_cast<VertexElementFormat>(999)), std::invalid_argument);

    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Position), MOJOSHADER_USAGE_POSITION);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Color), MOJOSHADER_USAGE_COLOR);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::TextureCoordinate), MOJOSHADER_USAGE_TEXCOORD);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Normal), MOJOSHADER_USAGE_NORMAL);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Binormal), MOJOSHADER_USAGE_BINORMAL);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Tangent), MOJOSHADER_USAGE_TANGENT);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::BlendIndices), MOJOSHADER_USAGE_BLENDINDICES);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::BlendWeight), MOJOSHADER_USAGE_BLENDWEIGHT);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Depth), MOJOSHADER_USAGE_DEPTH);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Fog), MOJOSHADER_USAGE_FOG);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::PointSize), MOJOSHADER_USAGE_POINTSIZE);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::Sample), MOJOSHADER_USAGE_SAMPLE);
    EXPECT_EQ(ToMojoShaderUsage(VertexElementUsage::TessellateFactor), MOJOSHADER_USAGE_TESSFACTOR);
    EXPECT_THROW((void) ToMojoShaderUsage(static_cast<VertexElementUsage>(999)), std::invalid_argument);
}

TEST(SdlGpuCompiledEffectVertexLayoutTest, BuildsOneAttributePerShaderInputLocatedByArrayIndex)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    // P0 (technique 0, pass 0): MainVertexShader declares float4 Position : POSITION0 and
    // float2 TexCoord : TEXCOORD0, in that order (see CnaConformanceEffect.fx's VertexIn struct).
    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);

    MOJOSHADER_sdlShaderData* vertex = nullptr;
    MOJOSHADER_sdlShaderData* pixel = nullptr;
    sdlGpuEffect->GetBoundShadersEXT(vertex, pixel);
    ASSERT_NE(vertex, nullptr);
    const MOJOSHADER_parseData* parseData = MOJOSHADER_sdlGetShaderParseData(vertex);
    ASSERT_NE(parseData, nullptr);

    // VertexPositionTexture's own layout (stride 20): a float4 shader input is satisfied by a
    // Vector3 declared element -- the vertex input assembler fills the missing w with 1.0, the same
    // rule every graphics API applies, so this is not a format mismatch.
    const std::vector<VertexElement> declaration = {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        VertexElement(12, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0),
    };

    const auto attributes = CNA::Internal::Renderers::SdlGpu::BuildCompiledEffectVertexAttributes(
        *parseData, declaration, /*bufferSlot=*/0);

    ASSERT_EQ(attributes.size(), 2u);
    EXPECT_EQ(attributes[0].location, 0u);
    EXPECT_EQ(attributes[0].buffer_slot, 0u);
    EXPECT_EQ(attributes[0].format, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3);
    EXPECT_EQ(attributes[0].offset, 0u);
    EXPECT_EQ(attributes[1].location, 1u);
    EXPECT_EQ(attributes[1].format, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2);
    EXPECT_EQ(attributes[1].offset, 12u);
}

TEST(SdlGpuCompiledEffectVertexLayoutTest, RefusesADeclarationMissingAShaderInput)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);

    MOJOSHADER_sdlShaderData* vertex = nullptr;
    MOJOSHADER_sdlShaderData* pixel = nullptr;
    sdlGpuEffect->GetBoundShadersEXT(vertex, pixel);
    ASSERT_NE(vertex, nullptr);
    const MOJOSHADER_parseData* parseData = MOJOSHADER_sdlGetShaderParseData(vertex);
    ASSERT_NE(parseData, nullptr);

    // Position only -- the shader also needs TexCoord0, which this declaration does not supply.
    const std::vector<VertexElement> declaration = {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
    };

    EXPECT_THROW(
        (void) CNA::Internal::Renderers::SdlGpu::BuildCompiledEffectVertexAttributes(
            *parseData, declaration, /*bufferSlot=*/0),
        System::NotSupportedException);
}

TEST(SdlGpuCompiledEffectTest, CapturedUniformSnapshotReflectsTheAppliedPassAndCurrentValues)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    // P0: MainVertexShader reads Transform (a float4x4 uniform); MainPixelShader reads Gain, Tint
    // and Lighting -- both stages have a non-empty uniform buffer to capture.
    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);

    std::vector<std::uint8_t> vertexBytes;
    std::vector<std::uint8_t> pixelBytes;
    sdlGpuEffect->CaptureUniformSnapshotEXT(vertexBytes, pixelBytes);
    EXPECT_FALSE(vertexBytes.empty());
    EXPECT_FALSE(pixelBytes.empty());
    // Each packed uniform occupies a whole number of 16-byte (float4-register) slots.
    EXPECT_EQ(vertexBytes.size() % 16u, 0u);
    EXPECT_EQ(pixelBytes.size() % 16u, 0u);

    // Gain is parameter 0 (see ReflectionMatchesTheConformanceSource); changing it and reapplying
    // the same pass must change the pixel shader's captured bytes, since MainPixelShader reads it.
    const float newGain = 0.75f;
    runtime->SetParameterValue(0, &newGain, sizeof(newGain));
    runtime->ApplyPass(0, deviceState, changes);
    std::vector<std::uint8_t> secondVertexBytes;
    std::vector<std::uint8_t> secondPixelBytes;
    sdlGpuEffect->CaptureUniformSnapshotEXT(secondVertexBytes, secondPixelBytes);
    EXPECT_NE(pixelBytes, secondPixelBytes);
}

TEST(SdlGpuCompiledEffectTest, BoundSamplerPersistsAcrossAPassThatDoesNotReassignIt)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    Texture2D white = Texture2D::CreateFromPixels(
        device, 1, 1, std::vector<std::uint8_t>{255, 255, 255, 255});
    // FxTexture is parameter 5, the last of the six reflected parameters (see
    // ReflectionMatchesTheConformanceSource); FxSampler is its only sampler, so it occupies
    // register/slot 0.
    runtime->SetParameterTexture(5, &white);

    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);  // P0: assigns FxSampler/FxTexture

    Texture* boundTexture = nullptr;
    SamplerState boundSampler;
    sdlGpuEffect->GetBoundSamplerEXT(0, /*vertexStage=*/false, boundTexture, boundSampler);
    EXPECT_EQ(boundTexture, &white);

    // StatePass assigns render states but not FxSampler/FxTexture again; the earlier binding must
    // still stand, matching real XNA GraphicsDevice.Textures/SamplerStates behavior.
    runtime->ApplyPass(1, deviceState, changes);
    boundTexture = nullptr;
    sdlGpuEffect->GetBoundSamplerEXT(0, /*vertexStage=*/false, boundTexture, boundSampler);
    EXPECT_EQ(boundTexture, &white);

    // The vertex stage never bound anything.
    Texture* vertexTexture = &white;
    sdlGpuEffect->GetBoundSamplerEXT(0, /*vertexStage=*/true, vertexTexture, boundSampler);
    EXPECT_EQ(vertexTexture, nullptr);
}

TEST(SdlGpuCompiledEffectVertexLayoutTest, LinksTheAppliedPassAndReturnsStableShaderModules)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr) << "SDLGPU created no runtime from CnaConformanceEffect.fxb";
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);  // P0: MainVertexShader/MainPixelShader

    const std::vector<VertexElement> declaration = {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        VertexElement(12, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0),
    };

    SDL_GPUShader* vertexShader = nullptr;
    SDL_GPUShader* pixelShader = nullptr;
    const auto attributes = sdlGpuEffect->LinkAndGetShadersEXT(declaration, vertexShader, pixelShader);
    EXPECT_NE(vertexShader, nullptr);
    EXPECT_NE(pixelShader, nullptr);
    EXPECT_EQ(attributes.size(), 2u);

    // Applying a different pass (StatePass, same MainVertexShader but a different pixel shader)
    // and linking again must not invalidate the first pair -- MojoShader's linker cache keeps
    // both alive for the context's whole lifetime, which is what makes it safe for a deferred
    // draw command to keep a linked pair around past this call.
    runtime->ApplyPass(1, deviceState, changes);
    SDL_GPUShader* secondVertexShader = nullptr;
    SDL_GPUShader* secondPixelShader = nullptr;
    (void) sdlGpuEffect->LinkAndGetShadersEXT(declaration, secondVertexShader, secondPixelShader);
    EXPECT_NE(secondPixelShader, pixelShader);  // StatePass links FlatPixelShader, not MainPixelShader
    EXPECT_NE(vertexShader, nullptr);
    EXPECT_NE(pixelShader, nullptr);
}

TEST(SdlGpuCompiledEffectDrawTest, DrawsIndexedAndNonIndexedPrimitivesWithTheAppliedPass)
{
    GraphicsDevice device;
    SdlGpuRenderer* renderer = RendererOf(device);
    if (renderer == nullptr) GTEST_SKIP() << "this build did not select the SDLGPU renderer";

    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr);
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    Texture2D white = Texture2D::CreateFromPixels(
        device, 1, 1, std::vector<std::uint8_t>{255, 255, 255, 255});
    // FxTexture is parameter 5 (see ReflectionMatchesTheConformanceSource).
    runtime->SetParameterTexture(5, &white);

    const BlendState blend = BlendState::AlphaBlend;
    const DepthStencilState depth = DepthStencilState::Default;
    const RasterizerState raster = RasterizerState::CullCounterClockwise;
    CompiledEffectDeviceState deviceState;
    deviceState.blend = &blend;
    deviceState.depthStencil = &depth;
    deviceState.rasterizer = &raster;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);  // P0: MainVertexShader/MainPixelShader

    GpuDrawParams params{};
    params.compiledEffectRuntime = sdlGpuEffect;

    // VertexIn declares float4 Position : POSITION0, float2 TexCoord : TEXCOORD0 (see
    // CnaConformanceEffect.fx); a Vector3 position is a legal narrower supply (the vertex input
    // assembler fills w=1), matching BuildsOneAttributePerShaderInputLocatedByArrayIndex.
    const VertexDeclaration declaration(20, {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        VertexElement(12, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0),
    });
    struct Vertex { float x, y, z, u, v; };
    const std::vector<Vertex> triangle = {
        {0.0f, 0.5f, 0.0f, 0.0f, 0.0f},
        {0.5f, -0.5f, 0.0f, 1.0f, 0.0f},
        {-0.5f, -0.5f, 0.0f, 0.0f, 1.0f},
    };

    auto nonIndexedVb = renderer->CreateVertexBuffer(3);
    nonIndexedVb->SetVertexDeclaration(declaration);
    nonIndexedVb->SetData(triangle.data(), 3, sizeof(Vertex));
    EXPECT_NO_THROW(renderer->DrawPrimitivesEx(*nonIndexedVb, Matrix::getIdentityProperty(),
                                               Matrix::getIdentityProperty(),
                                               Matrix::getIdentityProperty(),
                                               PrimitiveType::TriangleList, 1, params));

    runtime->ApplyPass(0, deviceState, changes);  // re-apply: a fresh command needs fresh capture
    auto indexedVb = renderer->CreateVertexBuffer(3);
    indexedVb->SetVertexDeclaration(declaration);
    indexedVb->SetData(triangle.data(), 3, sizeof(Vertex));
    auto ib = renderer->CreateIndexBuffer16(3);
    const std::uint16_t indices[3] = {0, 1, 2};
    ib->SetData16(indices, 3);
    EXPECT_NO_THROW(renderer->DrawIndexedPrimitivesEx(*indexedVb, *ib, Matrix::getIdentityProperty(),
                                                       Matrix::getIdentityProperty(),
                                                       Matrix::getIdentityProperty(),
                                                       PrimitiveType::TriangleList, 1, params));

    EXPECT_NO_THROW(renderer->Present());
}

TEST(SdlGpuCompiledEffectDrawTest, RendersTheAppliedPassesExpectedPixelsIntoARenderTarget)
{
    // FX-071 golden-pixel test: the real per-pixel proof that was missing while the
    // FX-071 investigation was open. RenderTarget2D::GetData() is real on this renderer (unlike
    // backbuffer readback, see sdlgpu_rendertarget2d_test.cpp), so this draws through
    // SdlGpuRenderer::DrawPrimitivesEx the same way DrawsIndexedAndNonIndexedPrimitivesWithTheApplied
    // Pass does, then reads the render target back and checks the centre pixel against values
    // independently verified against CnaConformanceEffect.fx's own arithmetic via a standalone,
    // CNA-code-free probe (tools/graphics/mojoshader_sdlgpu_probe --render): a 1x1 white FxTexture
    // sampled and multiplied through MainPixelShader's Tint/Gain/Lighting-preshader chain lands on
    // (6,13,19,26) -- see the P0 expectation below -- and FlatPixelShader's Tint*Weights[1]
    // preshader lands on (20,41,61,82).
    GraphicsDevice device;
    SdlGpuRenderer* renderer = RendererOf(device);
    if (renderer == nullptr) GTEST_SKIP() << "this build did not select the SDLGPU renderer";

    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr);
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    Texture2D white = Texture2D::CreateFromPixels(
        device, 1, 1, std::vector<std::uint8_t>{255, 255, 255, 255});
    runtime->SetParameterTexture(5, &white);  // FxTexture

    const VertexDeclaration declaration(20, {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        VertexElement(12, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0),
    });
    struct Vertex { float x, y, z, u, v; };
    // Full-screen quad in clip space: Transform is the identity, so MainVertexShader's
    // mul(Position, Transform) passes Position straight through -- these need to already be NDC.
    const std::vector<Vertex> quad = {
        {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f},
        {-1.0f, -1.0f, 0.0f, 0.0f, 1.0f},
        { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f},
        {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f},
        { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f},
        { 1.0f,  1.0f, 0.0f, 1.0f, 0.0f},
    };

    auto drawQuadAndReadCentre = [&](int techniqueIndex, int passIndex, const char* label) -> Color
    {
        RenderTarget2D rt(device, 8, 8);
        device.SetRenderTarget(&rt);
        device.Clear(Color(50, 50, 50, 255));  // a colour neither expected result is close to
        // Neither P0 nor P1 assign a CullMode render state of their own (only StatePass does), so
        // CompiledEffectDeviceState::rasterizer below is never consulted for these two passes --
        // it only matters to a pass that itself changes that state group. The device's own live
        // RasterizerState is what CaptureRenderState() actually reads at draw time, so it has to
        // be set here directly, the same way a real game would before issuing this draw.
        device.setRasterizerStateProperty(RasterizerState::CullNone);

        CompiledEffectDeviceState deviceState;
        CompiledEffectPassStateChanges changes;
        runtime->SetTechnique(techniqueIndex);
        runtime->ApplyPass(passIndex, deviceState, changes);

        GpuDrawParams params{};
        params.compiledEffectRuntime = sdlGpuEffect;

        auto vb = renderer->CreateVertexBuffer(6);
        vb->SetVertexDeclaration(declaration);
        vb->SetData(quad.data(), 6, sizeof(Vertex));
        EXPECT_NO_THROW(renderer->DrawPrimitivesEx(
            *vb, Matrix::getIdentityProperty(), Matrix::getIdentityProperty(),
            Matrix::getIdentityProperty(), PrimitiveType::TriangleList, 2, params)) << label;

        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        EXPECT_NO_THROW(renderer->Present()) << label;

        Color pixel(0, 0, 0, 0);
        const Rectangle centre(4, 4, 1, 1);
        rt.GetData(0, &centre, &pixel, 0, 1);
        return pixel;
    };

    // Technique 0 pass 0 (P0): MainVertexShader/MainPixelShader -- samples FxTexture, and its
    // preshader combines the Lighting struct's Intensity/Thresholds[0] via saturate(). With the
    // struct's compiled defaults as genuine XNA 4.0 reads them, Intensity 0.5 and Thresholds[0]
    // 0.9 (tests/reference/xna40/effect-struct-defaults/), that factor is saturate(1.4) = 1:
    // 255 * Tint (0.1, 0.2, 0.3, 0.4) * Gain 0.25 = (6, 13, 19, 26). The (3, 6, 10, 13) this used
    // to expect was MojoShader dropping the non-array members' defaults, which made the factor
    // 0.5 (2026-10-26 dependency audit A2v2 A-09).
    const Color mainPixel = drawQuadAndReadCentre(0, 0, "P0/MainPixelShader");
    EXPECT_NEAR(mainPixel.getRProperty(), 6, 3);
    EXPECT_NEAR(mainPixel.getGProperty(), 13, 3);
    EXPECT_NEAR(mainPixel.getBProperty(), 19, 3);
    EXPECT_NEAR(mainPixel.getAProperty(), 26, 3);

    // Technique 1 pass 0 (P1): MainVertexShader/FlatPixelShader -- no sampling at all, its
    // preshader combines the Tint and Weights[2] array parameters via a single MUL_SCALAR.
    const Color flatPixel = drawQuadAndReadCentre(1, 0, "P1/FlatPixelShader");
    EXPECT_NEAR(flatPixel.getRProperty(), 20, 3);
    EXPECT_NEAR(flatPixel.getGProperty(), 41, 3);
    EXPECT_NEAR(flatPixel.getBProperty(), 61, 3);
    EXPECT_NEAR(flatPixel.getAProperty(), 82, 3);
}

TEST(SdlGpuCompiledEffectDrawTest, StaticShaderCrossCompilesAndDrawsARepresentativeEffect)
{
    GraphicsDevice device;
    SdlGpuRenderer* renderer = RendererOf(device);
    if (renderer == nullptr) GTEST_SKIP() << NotSdlGpu(device);

    const SDL_GPUShaderFormat deviceFormats = SDL_GetGPUShaderFormats(renderer->Device());
    EXPECT_NE(MOJOSHADER_sdlGetShaderFormats() & deviceFormats, 0u);

    MOJOSHADER_sdlContext* context = renderer->GetMojoShaderContextEXT();
    ASSERT_NE(context, nullptr) << MOJOSHADER_sdlGetError(context);
    if (!MOJOSHADER_sdlSetShaderCrossTestMode(context, 1))
        GTEST_SKIP() << "this configuration does not link ShaderCross into MojoShader";

    // The shared matrix constructs a synthetic XNA Effect, links several shader pairs, executes
    // buffered/user and indexed/non-indexed draws, and checks distinct read-back colours. A stale
    // dynamic-loader path cannot pass: no SDL_shadercross shared object is present in this build,
    // and forcing this context makes every link use the statically linked compiler.
    CNA::TestSupport::RunCompiledEffectDrawContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, RefusesADrawWithNoVertexDeclaration)
{
    GraphicsDevice device;
    SdlGpuRenderer* renderer = RendererOf(device);
    if (renderer == nullptr) GTEST_SKIP() << "this build did not select the SDLGPU renderer";

    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr);
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);

    GpuDrawParams params{};
    params.compiledEffectRuntime = sdlGpuEffect;

    // No SetVertexDeclaration call -- DeclaredVertexLayout stays empty.
    auto vb = renderer->CreateVertexBuffer(3);
    struct Vertex { float x, y, z; };
    const std::vector<Vertex> triangle = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    vb->SetData(triangle.data(), 3, sizeof(Vertex));

    EXPECT_THROW(
        renderer->DrawPrimitivesEx(*vb, Matrix::getIdentityProperty(), Matrix::getIdentityProperty(),
                                   Matrix::getIdentityProperty(), PrimitiveType::TriangleList, 1, params),
        System::NotSupportedException);
}

TEST(SdlGpuCompiledEffectDrawTest, DrawsASpriteWithACompiledEffect)
{
    GraphicsDevice device;
    SdlGpuRenderer* renderer = RendererOf(device);
    if (renderer == nullptr) GTEST_SKIP() << "this build did not select the SDLGPU renderer";

    auto runtime = CreateRuntime(device, "CnaConformanceEffect.fxb");
    ASSERT_NE(runtime, nullptr);
    auto* sdlGpuEffect =
        dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(runtime.get());
    ASSERT_NE(sdlGpuEffect, nullptr);

    Texture2D white = Texture2D::CreateFromPixels(
        device, 1, 1, std::vector<std::uint8_t>{255, 255, 255, 255});
    runtime->SetParameterTexture(5, &white);  // FxTexture

    CompiledEffectDeviceState deviceState;
    CompiledEffectPassStateChanges changes;
    runtime->SetTechnique(0);
    runtime->ApplyPass(0, deviceState, changes);  // P0: MainVertexShader/MainPixelShader

    // FX-071: exercised at the level SdlGpuRenderer::QueueSprite is reachable from
    // directly, the same way this file's other lower-level tests bypass Effect/GraphicsDevice, to
    // isolate the SpriteBatch draw route from the public Effect(device, bytecode)/SpriteBatch::Begin
    // construction path (both now work, since SupportsCompiledEffects() is true).
    const CNA::Internal::Renderers::SdlGpu::SdlGpuSampledTextureEXT nativeTexture =
        CNA::Internal::Renderers::SdlGpu::ResolveSampledTextureEXT(
            &white.GetRenderer(), "SpriteBatchCompiledEffectTest");
    GpuDrawParams drawParams;
    drawParams.compiledEffectRuntime = sdlGpuEffect;
    EXPECT_NO_THROW(renderer->QueueSprite(
        white.GetRenderer(), nativeTexture, 0.0f, 0.0f, 1.0f, 1.0f, Rectangle(0, 0, 1, 1), Color::White,
        0.0f, Vector2::getZeroProperty(), SpriteEffects::None, 0.0f, Matrix::getIdentityProperty(),
        /*textureFilter=*/0, /*addressU=*/1, /*addressV=*/1, /*addressW=*/1,
        /*maxAnisotropy=*/4, /*maxMipLevel=*/0, /*lodBias=*/0.0f,
        /*customEffect=*/nullptr, /*compiledParams=*/&drawParams));

    EXPECT_NO_THROW(renderer->Present());
}

TEST(SdlGpuCompiledEffectTest, EveryCommittedStockEffectParses)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr)
        GTEST_SKIP() << "this build did not select the SDLGPU renderer";

    for (const char* name : {"SpriteEffect.fxb", "BasicEffect.fxb", "AlphaTestEffect.fxb",
                             "DualTextureEffect.fxb", "EnvironmentMapEffect.fxb",
                             "SkinnedEffect.fxb"})
    {
        auto runtime = CreateRuntime(device, name);
        ASSERT_NE(runtime, nullptr) << name;
        EXPECT_FALSE(runtime->GetDescription().techniques.empty()) << name;
    }
}

TEST(SdlGpuCompiledEffectTest, SharedBackendConformanceContract)
{
    // FX-060/FX-071: the same cross-renderer contract FNA3D's
    // Fna3dCompiledEffectTest.SharedBackendConformanceContract runs -- format, reflection,
    // techniques/passes, render state, state policy, samplers, texture binding, clone and
    // lifetime -- now through the public Effect/GraphicsDevice API, since SupportsCompiledEffects()
    // is true.
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectContract(device);
}


// FX-084/FX-086: the shared draw matrix. Each of these renders the compiled effect's
// own Tint parameter into a render target and reads it back, so a draw that silently used a stock
// shader -- or bound an attribute from the wrong stream -- fails instead of passing quietly.

TEST(SdlGpuCompiledEffectDrawTest, SharedDrawMatrixContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectDrawContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedPackedVertexColorContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectPackedVertexColorContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedMultiStreamDrawContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectMultiStreamDrawContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedInstancingDrawContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectInstancingDrawContract(device);
}

// FX-147: base-instance drawing through a compiled XNA effect. RRC-043 made this
// renderer report BaseInstanceDrawing, and its compiled route expands the per-instance stream on
// the host from GpuDrawParams::firstInstance; InstancedDrawRangeTest's base-instance cases draw
// through BasicEffect, so they pass whatever that route does with the first instance.
//
// The effect is the shared suite's Effect Framework bytecode, constructed through the public
// Effect class: its vertex shader is `oPos = mul(POSITION0 + TEXCOORD0 * StreamMix, Transform)`
// and its pixel shader writes `Tint`. Instance record k moves a quarter-width quad k quarters
// right, so the painted columns of the read-back target name exactly the records the draw read,
// and only the compiled pass paints them in Tint.
TEST(SdlGpuCompiledEffectDrawTest, BaseInstanceDrawReadsInstanceRecordsFromFirstInstance)
{
    GraphicsDevice device;
    if (RendererOf(device) == nullptr)
        GTEST_SKIP() << "this build did not select the SDLGPU renderer";
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    ASSERT_TRUE(device.SupportsCapability(CNA::GraphicsCapability::Instancing));
    ASSERT_TRUE(device.SupportsRendererFeatureEXT(CNA::RendererFeature::BaseInstanceDrawing))
        << "SDLGPU has reported base-instance drawing since RRC-043";

    Effect effect(device,
                  CNA::TestSupport::BuildSyntheticDrawableEffect(/*readsSecondStream=*/true));
    auto& parameters = effect.getParametersProperty();
    parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
    parameters["Tint"]->SetValue(Microsoft::Xna::Framework::Vector4(0.5f, 0.25f, 0.75f, 1.0f));
    parameters["StreamMix"]->SetValue(Microsoft::Xna::Framework::Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    EffectPass& pass = *effect.getTechniquesProperty()[0]->getPassesProperty()[1];

    struct PositionVertex { float x, y, z; };
    struct InstanceVertex { float x, y, z, w; };
    const VertexDeclaration positions(static_cast<int>(sizeof(PositionVertex)), {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
    });
    const VertexDeclaration offsets(static_cast<int>(sizeof(InstanceVertex)), {
        VertexElement(0, VertexElementFormat::Vector4, VertexElementUsage::TextureCoordinate, 0),
    });
    const PositionVertex quad[6] = {
        {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, {-0.5f, -1.0f, 0.0f},
        {-1.0f,  1.0f, 0.0f}, {-0.5f, -1.0f, 0.0f}, {-0.5f,  1.0f, 0.0f},
    };
    constexpr int kRecords = 4;
    const InstanceVertex perInstance[kRecords] = {
        {0.0f, 0.0f, 0.0f, 0.0f}, {0.5f, 0.0f, 0.0f, 0.0f},
        {1.0f, 0.0f, 0.0f, 0.0f}, {1.5f, 0.0f, 0.0f, 0.0f},
    };
    const std::uint16_t indices[6] = {0, 1, 2, 3, 4, 5};

    VertexBuffer positionBuffer(device, positions, 6, BufferUsage::None);
    positionBuffer.SetDataRaw(quad, 6, static_cast<int>(sizeof(PositionVertex)));
    VertexBuffer instanceBuffer(device, offsets, kRecords, BufferUsage::None);
    instanceBuffer.SetDataRaw(perInstance, kRecords, static_cast<int>(sizeof(InstanceVertex)));
    IndexBuffer indexBuffer(device, IndexElementSize::SixteenBits, 6, BufferUsage::None);
    indexBuffer.SetData(indices, 6);

    // Column k covers pixels 4k..4k+3; its probe sits two pixels inside either edge.
    RenderTarget2D target(device, 4 * kRecords, 8);
    const Color clear(9, 19, 29, 255);
    // One character per column: '#' painted in Tint, '.' still the clear colour, '?' anything else.
    const auto render = [&](const std::function<void()>& issue) -> std::string {
        device.SetRenderTarget(&target);
        device.Clear(clear);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        pass.Apply();
        device.SetVertexBuffers({VertexBufferBinding(&positionBuffer, 0, 0),
                                 VertexBufferBinding(&instanceBuffer, 0, 1)});
        device.setIndicesProperty(&indexBuffer);
        std::exception_ptr failure;
        try { issue(); } catch (...) { failure = std::current_exception(); }
        device.setIndicesProperty(nullptr);
        device.SetVertexBuffer(nullptr);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        if (failure) std::rethrow_exception(failure);

        std::string columns;
        for (int column = 0; column < kRecords; ++column)
        {
            Color pixel(0, 0, 0, 0);
            const Rectangle probe(4 * column + 2, 4, 1, 1);
            target.GetData(0, &probe, &pixel, 0, 1);
            const bool tint = std::abs(pixel.getRProperty() - 128) <= 3 &&
                              std::abs(pixel.getGProperty() - 64) <= 3 &&
                              std::abs(pixel.getBProperty() - 191) <= 3 &&
                              pixel.getAProperty() == 255;
            columns += pixel == clear ? '.' : (tint ? '#' : '?');
        }
        return columns;
    };
    const auto drawFrom = [&](int instanceCount, int firstInstance) {
        return render([&] {
            device.DrawInstancedPrimitivesBaseInstanceEXT(
                PrimitiveType::TriangleList, 0, 0, 6, 0, 2, instanceCount, firstInstance);
        });
    };

    EXPECT_EQ(drawFrom(1, 0), "#...") << "first instance 0 reads record 0";
    // A route that read from record 0 regardless paints "#..." and "##.." for the next three.
    EXPECT_EQ(drawFrom(1, 1), ".#..") << "first instance 1 must read record 1, not record 0";
    EXPECT_EQ(drawFrom(2, 1), ".##.") << "drawn instance i must read record 1 + i";
    EXPECT_EQ(drawFrom(2, 2), "..##") << "the last record of the stream must be reachable";
    EXPECT_THROW(drawFrom(2, 3), System::ArgumentOutOfRangeException)
        << "records 3 and 4 of a four-record stream must be refused, not clamped or wrapped";
    EXPECT_EQ(render([&] {
                  device.DrawInstancedPrimitives(PrimitiveType::TriangleList, 0, 0, 6, 0, 2, 2);
              }),
              "##..")
        << "XNA's DrawInstancedPrimitives must start at record 0 again after an offset draw";
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchPixelOnlyContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchPixelOnlyContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchDeviceTextureSlotContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchDeviceTextureSlotContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedOrientationContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectOrientationContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedEffectSwitchingContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSwitchingContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSamplerPixelContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::CompiledEffectSamplerContractOptions options;
    CNA::TestSupport::RunCompiledEffectSamplerPixelContract(device, options);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedStockLayoutIsolationContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectStockLayoutIsolationContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedPassSelectionContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectPassSelectionContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedStockDrawIsolationContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectStockDrawIsolationContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedRenderTargetSourceContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectRenderTargetSourceContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchRenderTargetSourceContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchRenderTargetSourceContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchMultiPassContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchMultiPassContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchTextureSlotContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchTextureSlotContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedCubeAndVolumeSamplerContract)
{
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectCubeAndVolumeSamplerContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, QueuedVolumeSamplerRetainsTextureUntilReplay)
{
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";

    namespace Fx = CNA::TestSupport::EffectFormat;
    Effect effect(device, CNA::TestSupport::BuildSyntheticSamplingEffect({
        {Fx::SampMagFilter, Fx::FilterPoint},
        {Fx::SampMinFilter, Fx::FilterPoint},
        {Fx::SampMipFilter, Fx::FilterPoint},
        {Fx::SampAddressU, Fx::AddressClamp},
        {Fx::SampAddressV, Fx::AddressClamp},
        {Fx::SampAddressW, Fx::AddressWrap},
    }, 0, CNA::TestSupport::SyntheticSamplerKind::Sampler3D));
    effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
    effect.getParametersProperty()["Tint"]->SetValue(
        Microsoft::Xna::Framework::Vector4(1.0f, 1.0f, 1.0f, 1.0f));

    auto volume = std::make_unique<Texture3D>(
        device, 2, 2, 2, /*mipMap=*/false, SurfaceFormat::Color);
    const Color texels[8] = {
        Color(255, 0, 0, 255), Color(255, 0, 0, 255),
        Color(255, 0, 0, 255), Color(255, 0, 0, 255),
        Color(0, 0, 255, 255), Color(0, 0, 255, 255),
        Color(0, 0, 255, 255), Color(0, 0, 255, 255),
    };
    volume->SetData(texels, 8);
    effect.getParametersProperty()["FxTexture"]->SetValue(volume.get());

    CNA::TestSupport::SamplingQuadVertexXYZ quad[6];
    // W=1.25 must wrap to the first (red) slice. A dropped/hard-coded AddressW clamps to the
    // second (blue) slice, so this is also the missing end-to-end AddressW discriminator.
    CNA::TestSupport::FillSamplingQuadXYZ(quad, 0.5f, 0.5f, 1.25f);
    const VertexDeclaration declaration = CNA::TestSupport::SamplingQuadDeclarationXYZ();
    RenderTarget2D target(device, 8, 8);
    device.SetRenderTarget(&target);
    device.Clear(Color(9, 19, 29, 255));
    device.setRasterizerStateProperty(RasterizerState::CullNone);
    device.setDepthStencilStateProperty(DepthStencilState::None);
    device.setBlendStateProperty(BlendState::Opaque);
    effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
    device.DrawUserPrimitives(
        PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2, declaration);

    // SDLGPU submits the draw only when the target is consumed below. Destroying the public
    // object here therefore proves that the queued sampler binding, rather than the wrapper,
    // owns the native volume until replay completes.
    volume.reset();
    device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
    Color centre(0, 0, 0, 0);
    const Rectangle probe(4, 4, 1, 1);
    target.GetData(0, &probe, &centre, 0, 1);
    EXPECT_NEAR(centre.getRProperty(), 255, 3);
    EXPECT_NEAR(centre.getGProperty(), 0, 3);
    EXPECT_NEAR(centre.getBProperty(), 0, 3);
}

TEST(SdlGpuCompiledEffectDrawTest, QueuedDrawRetainsShadersAfterEffectDestruction)
{
    GraphicsDevice device;
    // The read-back pixels are every compiled-effect renderer's contract, so they run on whichever
    // one is active; only the pipeline-cache lease at the end is SDLGPU's own (null elsewhere).
    SdlGpuRenderer* renderer = RendererOf(device);
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";

    namespace Fx = CNA::TestSupport::EffectFormat;
    auto effect = std::make_unique<Effect>(
        device,
        CNA::TestSupport::BuildSyntheticSamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        }));
    effect->getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
    effect->getParametersProperty()["Tint"]->SetValue(
        Microsoft::Xna::Framework::Vector4(1.0f, 1.0f, 1.0f, 1.0f));

    Texture2D source(device, 1, 1);
    const Color sourcePixel[1] = {Color(227, 31, 73, 255)};
    source.SetData(sourcePixel, 1);
    effect->getParametersProperty()["FxTexture"]->SetValue(&source);

    CNA::TestSupport::SamplingQuadVertex quad[6];
    CNA::TestSupport::FillSamplingQuad(quad, 0.5f, 0.5f);
    const VertexDeclaration declaration = CNA::TestSupport::SamplingQuadDeclaration();
    RenderTarget2D target(device, 8, 8);
    device.SetRenderTarget(&target);
    device.Clear(Color(9, 19, 29, 255));
    device.setRasterizerStateProperty(RasterizerState::CullNone);
    device.setDepthStencilStateProperty(DepthStencilState::None);
    device.setBlendStateProperty(BlendState::Opaque);
    effect->getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
    device.DrawUserPrimitives(
        PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2, declaration);

    // DrawUserPrimitives has already accepted the draw, but SDLGPU will not create its pipeline
    // or encode it until the target is consumed below. The queued command must therefore retain
    // the applied pass's native shaders independently of the public Effect wrapper.
    effect.reset();
    device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
    Color centre(0, 0, 0, 0);
    const Rectangle probe(4, 4, 1, 1);
    target.GetData(0, &probe, &centre, 0, 1);
    EXPECT_NEAR(centre.getRProperty(), sourcePixel[0].getRProperty(), 3);
    EXPECT_NEAR(centre.getGProperty(), sourcePixel[0].getGProperty(), 3);
    EXPECT_NEAR(centre.getBProperty(), sourcePixel[0].getBProperty(), 3);
    if (renderer != nullptr)
    {
        EXPECT_EQ(renderer->GetCompiledEffectPipelineCacheSizeEXT(), 0u)
            << "the deferred command's lease must evict its pipeline after replay";
    }
}

TEST(SdlGpuCompiledEffectDrawTest, QueuedSpriteRetainsShadersAfterEffectDisposal)
{
    GraphicsDevice device;
    // The read-back pixels are every compiled-effect renderer's contract, so they run on whichever
    // one is active; only the pipeline-cache lease at the end is SDLGPU's own (null elsewhere).
    SdlGpuRenderer* renderer = RendererOf(device);
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";

    constexpr int kSize = 8;
    auto effect = std::make_unique<Effect>(
        device, CNA::TestSupport::BuildSyntheticDrawableEffect());
    effect->getParametersProperty()["Transform"]->SetValue(Matrix::CreateOrthographicOffCenter(
        0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, -1.0f, 1.0f));
    effect->getParametersProperty()["Tint"]->SetValue(
        Microsoft::Xna::Framework::Vector4(0.25f, 0.5f, 0.75f, 1.0f));

    Texture2D source(device, 1, 1);
    const Color white[1] = {Color::White};
    source.SetData(white, 1);
    RenderTarget2D target(device, kSize, kSize);
    device.SetRenderTarget(&target);
    device.Clear(Color(9, 19, 29, 255));

    SpriteBatch batch(device);
    batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, nullptr, nullptr, nullptr,
                effect.get());
    batch.Draw(source, Rectangle(0, 0, kSize, kSize), Color::White);
    batch.End();

    // End queues the sprite geometry but SDLGPU still resolves the compiled pipeline at replay.
    // Disposing and releasing the only public Effect owner must not invalidate that already-issued
    // sprite; Dispose resets the compiled runtime immediately.
    effect->Dispose();
    effect.reset();
    device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
    Color centre(0, 0, 0, 0);
    const Rectangle probe(kSize / 2, kSize / 2, 1, 1);
    target.GetData(0, &probe, &centre, 0, 1);
    EXPECT_NEAR(centre.getRProperty(), 64, 3);
    EXPECT_NEAR(centre.getGProperty(), 128, 3);
    EXPECT_NEAR(centre.getBProperty(), 191, 3);
    if (renderer != nullptr)
    {
        EXPECT_EQ(renderer->GetCompiledEffectPipelineCacheSizeEXT(), 0u)
            << "the deferred sprite's lease must evict its pipeline after replay";
    }
}

TEST(SdlGpuCompiledEffectDrawTest, RecreatedEffectsReceiveDistinctStablePipelineIdentities)
{
    GraphicsDevice device;
    SdlGpuRenderer* renderer = RendererOf(device);
    if (renderer == nullptr ||
        !CNA::TestSupport::SupportsCompiledEffects(device))
    {
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    }

    struct ClipVertex { float x, y, z; };
    const ClipVertex quad[6] = {
        {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
        {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
    };
    const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
    });
    const auto effectBytes = CNA::TestSupport::BuildSyntheticDrawableEffect();
    const Microsoft::Xna::Framework::Vector4 tint(0.2f, 0.5f, 0.8f, 1.0f);

    std::vector<std::uint64_t> seenIdentities;

    // Vulkan happens to retain shader wrappers through its pipeline objects, while the D3D12 and
    // Metal backends free them immediately after the Effect releases its linked program.
    // Therefore native wrapper addresses are not a cross-backend cache identity. Recreate the
    // same Effect and alternate its two discriminating programs: pass 0 writes Tint.yzxw, while
    // StatePass writes Tint unchanged. Every newly linked program must receive a fresh identity,
    // and relinking it before destruction must preserve that identity.
    for (int iteration = 0; iteration < 8; ++iteration)
    {
        const bool swizzled = (iteration % 2) == 0;
        auto effect = std::make_unique<Effect>(device, effectBytes);
        effect->getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect->getParametersProperty()["Tint"]->SetValue(tint);
        effect->getTechniquesProperty()[0]->getPassesProperty()[swizzled ? 0 : 1]->Apply();

        auto* runtime = dynamic_cast<CNA::Internal::Renderers::SdlGpu::SdlGpuCompiledEffect*>(
            effect->GetCompiledRuntimePtr());
        ASSERT_NE(runtime, nullptr);

        RenderTarget2D target(device, 8, 8);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        device.DrawUserPrimitives(
            PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2, declaration);

        const std::uint64_t identity = runtime->LinkedProgramIdentityEXT();
        ASSERT_NE(identity, 0u);
        EXPECT_EQ(std::find(seenIdentities.begin(), seenIdentities.end(), identity),
                  seenIdentities.end())
            << "a destroyed program's cache identity was recycled at iteration " << iteration;
        seenIdentities.push_back(identity);

        // Applying and queueing the exact same pass again hits MojoShader's linker cache. Its
        // identity must remain the one already folded into this renderer's pipeline key.
        effect->getTechniquesProperty()[0]->getPassesProperty()[swizzled ? 0 : 1]->Apply();
        device.DrawUserPrimitives(
            PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2, declaration);
        EXPECT_EQ(runtime->LinkedProgramIdentityEXT(), identity);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre(0, 0, 0, 0);
        const Rectangle probe(4, 4, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        const Color expected = swizzled ? Color(128, 204, 51, 255)
                                       : Color(51, 128, 204, 255);
        EXPECT_NEAR(centre.getRProperty(), expected.getRProperty(), 3) << "iteration " << iteration;
        EXPECT_NEAR(centre.getGProperty(), expected.getGProperty(), 3) << "iteration " << iteration;
        EXPECT_NEAR(centre.getBProperty(), expected.getBProperty(), 3) << "iteration " << iteration;

        EXPECT_EQ(renderer->GetCompiledEffectPipelineCacheSizeEXT(), 1u)
            << "the live effect should retain and reuse its one immutable pipeline";
        effect->Dispose();
        effect.reset();
        EXPECT_EQ(renderer->GetCompiledEffectPipelineCacheSizeEXT(), 0u)
            << "a destroyed effect must not leave an unreachable GPU pipeline cached";
    }
}

TEST(SdlGpuCompiledEffectDrawTest, DeferredCompiledSpriteSurvivesTextureDestructionBeforeEnd)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";

    constexpr int kSize = 8;
    Effect effect(device, CNA::TestSupport::BuildSyntheticDrawableEffect());
    effect.getParametersProperty()["Transform"]->SetValue(Matrix::CreateOrthographicOffCenter(
        0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, -1.0f, 1.0f));
    effect.getParametersProperty()["Tint"]->SetValue(
        Microsoft::Xna::Framework::Vector4(0.25f, 0.5f, 0.75f, 1.0f));

    auto source = std::make_unique<Texture2D>(device, 1, 1);
    const Color white[1] = {Color::White};
    source->SetData(white, 1);
    RenderTarget2D target(device, kSize, kSize);
    device.SetRenderTarget(&target);
    device.Clear(Color(9, 19, 29, 255));

    SpriteBatch batch(device);
    batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, nullptr, nullptr, nullptr, &effect);
    batch.Draw(*source, Rectangle(0, 0, kSize, kSize), Color::White);

    // FNA's deferred textureInfo array holds a managed Texture2D reference through FlushBatch.
    // CNA must provide the same lifetime without dereferencing a dead C++ renderer wrapper here.
    source.reset();
    batch.End();
    device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

    Color centre(0, 0, 0, 0);
    const Rectangle probe(kSize / 2, kSize / 2, 1, 1);
    target.GetData(0, &probe, &centre, 0, 1);
    EXPECT_NEAR(centre.getRProperty(), 64, 3);
    EXPECT_NEAR(centre.getGProperty(), 128, 3);
    EXPECT_NEAR(centre.getBProperty(), 191, 3);
}

TEST(SdlGpuCompiledEffectDrawTest, AbandonedQueuedDrawReleasesShadersBeforeRendererContext)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";

    {
        auto effect = std::make_unique<Effect>(
            device, CNA::TestSupport::BuildSyntheticDrawableEffect());
        effect->getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect->getParametersProperty()["Tint"]->SetValue(
            Microsoft::Xna::Framework::Vector4(0.25f, 0.5f, 0.75f, 1.0f));

        struct ClipVertex { float x, y, z; };
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        RenderTarget2D target(device, 8, 8);
        device.SetRenderTarget(&target);
        effect->getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(
            PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2, declaration);

        // Deliberately neither unbind nor consume the target. This leaves the lease queued after
        // its Effect and target wrappers are gone, so GraphicsDevice teardown must discard the
        // command while MojoShader's context is still valid.
        effect.reset();
    }
}

TEST(SdlGpuCompiledEffectDrawTest, SharedManyDrawsContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectManyDrawsContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedTruncationContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectTruncationContract(device);
}

// Renderer-neutral draw contracts first carried by the retired METAL renderer (AM4-144/146) and by
// WebGPU (WEBGPU-160/170/208); every compiled-effect family runs them from
// CompiledEffectConformance.hpp.
// Shader Model 1-3 on the MojoShader SPIR-V route, which SDLGPU and WebGPU share (EasyGL's
// sections are the oracle): ps_3_0's vPos is D3D9's integer pixel, not the pixel centre FragCoord
// carries; vFace is positive on XNA's clockwise front face although this renderer's native front
// face is counter-clockwise; and TEXBEM/TEXBEML read the texture stage's bump-environment matrix
// from the two float4s MojoShader appends to the uniform block.
TEST(SdlGpuCompiledEffectDrawTest, SharedRasterInputContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectRasterInputContract(device);
}

// D3D9 BEM arithmetic and unchanged TEXBEM/L pixel oracles must execute after the pin move.
TEST(SdlGpuCompiledEffectDrawTest, SharedLegacyBumpEnvironmentContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectLegacyBumpEnvironmentContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, AnUnboundSampledTextureStillRefuses)
{
    using namespace CNA::TestSupport;
    using namespace Microsoft::Xna::Framework;
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(64, 64));
    if (RendererOf(device) == nullptr) GTEST_SKIP() << NotSdlGpu(device);
    SyntheticEffectOptions options;
    options.includeDrawableProgram = true;
    options.includeSampler = true;
    options.pixelShaderSamplesTexture = true;
    Effect effect(device, BuildSyntheticEffect(options));
    effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
    const VertexDeclaration declaration(20, {
        VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        VertexElement(12, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0),
    });
    const float triangle[] = {-1, 1, 0, 0, 0, -1, -1, 0, 0, 1, 1, -1, 0, 1, 1};
    effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
    // SDLGPU's named missing-image refusal applies to real texture reads, including after
    // adding a neutral binding for BEM's matrix-only sampler metadata.
    try
    {
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(triangle), 0, 1, declaration);
        FAIL() << "a sampled image without a binding must not receive the BEM-only fallback";
    }
    catch (const std::runtime_error& error)
    {
        EXPECT_NE(std::string(error.what()).find("no texture is bound to it"), std::string::npos)
            << error.what();
    }
}

TEST(SdlGpuCompiledEffectDrawTest, SharedLegacyRegisterDepthOutputContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectLegacyDepthOutputContract(device, /*registerOnly=*/true);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedHalfPixelCoverageContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectHalfPixelCoverageContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchSamplerContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchSamplerContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedDeviceSamplerAfterApplyContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectDeviceSamplerAfterApplyContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedDeviceTextureSlotAfterApplyContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectDeviceTextureSlotAfterApplyContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedMrtWriteMaskContract)
{
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectMrtWriteMaskContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, VertexVector4TextureAndSamplerReachTheDraw)
{
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectVertexTextureContract(device, SurfaceFormat::Vector4);
}

TEST(SdlGpuCompiledEffectDrawTest, VertexSingleTextureAndSamplerReachTheDraw)
{
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectVertexTextureContract(device, SurfaceFormat::Single);
}

TEST(SdlGpuCompiledEffectDrawTest, VertexTextureAndEffectOutliveTheirDeferredDraw)
{
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectVertexTextureContract(device, SurfaceFormat::Vector4, true);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedLodBiasRegisterContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    const CNA::TestSupport::CompiledEffectSamplerContractOptions options;
    CNA::TestSupport::RunCompiledEffectLodBiasRegisterContract(device, options);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedLodBiasPerDrawContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    const CNA::TestSupport::CompiledEffectSamplerContractOptions options;
    CNA::TestSupport::RunCompiledEffectLodBiasPerDrawContract(device, options);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedAddressWContract)
{
    GraphicsDevice device(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
                          PresentationParameters::CreateWindowedEXT(800, 480));
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectAddressWContract(device);
}

TEST(SdlGpuCompiledEffectDrawTest, SharedSpriteBatchAlternationContract)
{
    GraphicsDevice device;
    if (!CNA::TestSupport::SupportsCompiledEffects(device))
        GTEST_SKIP() << "selected renderer does not execute XNA Effect Framework bytecode";
    CNA::TestSupport::RunCompiledEffectSpriteBatchAlternationContract(device);
}

#endif  // CNA_SDLGPU_COMPILED_EFFECTS
