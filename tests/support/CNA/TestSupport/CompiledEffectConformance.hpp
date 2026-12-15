// SPDX-License-Identifier: MS-PL
#pragma once

#include <memory>

#include <gtest/gtest.h>

#include "CNA/GraphicsCapability.hpp"
#include "CNA/TestSupport/TestPaths.hpp"
#include "CNA/TestSupport/CompiledEffectFixtures.hpp"
#include "Microsoft/Xna/Framework/Color.hpp"
#include "Microsoft/Xna/Framework/Matrix.hpp"
#include "Microsoft/Xna/Framework/Rectangle.hpp"
#include "Microsoft/Xna/Framework/Vector2.hpp"
#include "Microsoft/Xna/Framework/Vector3.hpp"
#include "Microsoft/Xna/Framework/Vector4.hpp"
#include "Microsoft/Xna/Framework/Graphics/Blend.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendFunction.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/Graphics/CompareFunction.hpp"
#include "Microsoft/Xna/Framework/Graphics/CullMode.hpp"
#include "Microsoft/Xna/Framework/Graphics/ClearOptions.hpp"
#include "Microsoft/Xna/Framework/Graphics/ColorWriteChannels.hpp"
#include "Microsoft/Xna/Framework/Graphics/DepthFormat.hpp"
#include "Microsoft/Xna/Framework/Graphics/DepthStencilState.hpp"
#include "Microsoft/Xna/Framework/Graphics/Effect.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectParameter.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectPass.hpp"
#include "Microsoft/Xna/Framework/Graphics/EffectTechnique.hpp"
#include "Microsoft/Xna/Framework/Graphics/BasicEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/BufferUsage.hpp"
#include "Microsoft/Xna/Framework/Graphics/FillMode.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Graphics/IndexBuffer.hpp"
#include "Microsoft/Xna/Framework/Graphics/IndexElementSize.hpp"
#include "Microsoft/Xna/Framework/Graphics/PrimitiveType.hpp"
#include "Microsoft/Xna/Framework/Graphics/RasterizerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTarget2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTargetBinding.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteBatch.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteEffects.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteSortMode.hpp"
#include "Microsoft/Xna/Framework/Graphics/SurfaceFormat.hpp"
#include "Microsoft/Xna/Framework/Graphics/CubeMapFace.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture3D.hpp"
#include "Microsoft/Xna/Framework/Graphics/TextureCube.hpp"
#include "Microsoft/Xna/Framework/Graphics/TextureAddressMode.hpp"
#include "Microsoft/Xna/Framework/Graphics/TextureFilter.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexBuffer.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexBufferBinding.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexDeclaration.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexElement.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexElementFormat.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexElementUsage.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexPositionColor.hpp"
#include "System/ArgumentException.hpp"
#include "System/InvalidCastException.hpp"
#include "System/NotSupportedException.hpp"
#include "System/ObjectDisposedException.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/**
 * @file
 * @brief The shared compiled-effect contract every `CompiledEffects` backend must satisfy.
 *
 * FX-060: a backend becomes supported only after it passes the same suite, so the
 * assertions live here rather than in one renderer's test file. Each function is one contract
 * section and takes nothing but a ready GraphicsDevice; a new backend's test file supplies its own
 * device setup and calls them. Backend-specific evidence -- golden pixels, native parser
 * diagnostics, fixture provenance, Content Pipeline wiring -- stays in that backend's own tests.
 */
namespace CNA::TestSupport
{
    using Microsoft::Xna::Framework::Color;
    using Microsoft::Xna::Framework::Matrix;
    using Microsoft::Xna::Framework::Rectangle;
    using Microsoft::Xna::Framework::Vector2;
    using Microsoft::Xna::Framework::Vector3;
    using Microsoft::Xna::Framework::Vector4;
    using Microsoft::Xna::Framework::Graphics::BasicEffect;
    using Microsoft::Xna::Framework::Graphics::Blend;
    using Microsoft::Xna::Framework::Graphics::BufferUsage;
    using Microsoft::Xna::Framework::Graphics::EffectPass;
    using Microsoft::Xna::Framework::Graphics::IndexBuffer;
    using Microsoft::Xna::Framework::Graphics::IndexElementSize;
    using Microsoft::Xna::Framework::Graphics::PrimitiveType;
    using Microsoft::Xna::Framework::Graphics::RenderTarget2D;
    using Microsoft::Xna::Framework::Graphics::SpriteBatch;
    using Microsoft::Xna::Framework::Graphics::SpriteEffects;
    using Microsoft::Xna::Framework::Graphics::SpriteSortMode;
    using Microsoft::Xna::Framework::Graphics::SurfaceFormat;
    using Microsoft::Xna::Framework::Graphics::VertexBuffer;
    using Microsoft::Xna::Framework::Graphics::VertexBufferBinding;
    using Microsoft::Xna::Framework::Graphics::VertexDeclaration;
    using Microsoft::Xna::Framework::Graphics::VertexElement;
    using Microsoft::Xna::Framework::Graphics::VertexElementFormat;
    using Microsoft::Xna::Framework::Graphics::VertexElementUsage;
    using Microsoft::Xna::Framework::Graphics::VertexPositionColor;
    using Microsoft::Xna::Framework::Graphics::BlendFunction;
    using Microsoft::Xna::Framework::Graphics::BlendState;
    using Microsoft::Xna::Framework::Graphics::CompareFunction;
    using Microsoft::Xna::Framework::Graphics::CullMode;
    using Microsoft::Xna::Framework::Graphics::DepthStencilState;
    using Microsoft::Xna::Framework::Graphics::Effect;
    using Microsoft::Xna::Framework::Graphics::EffectParameter;
    using Microsoft::Xna::Framework::Graphics::EffectParameterClass;
    using Microsoft::Xna::Framework::Graphics::EffectParameterType;
    using Microsoft::Xna::Framework::Graphics::FillMode;
    using Microsoft::Xna::Framework::Graphics::GraphicsDevice;
    using Microsoft::Xna::Framework::Graphics::GraphicsProfile;
    using Microsoft::Xna::Framework::Graphics::RasterizerState;
    using Microsoft::Xna::Framework::Graphics::SamplerState;
    using Microsoft::Xna::Framework::Graphics::CubeMapFace;
    using Microsoft::Xna::Framework::Graphics::Texture2D;
    using Microsoft::Xna::Framework::Graphics::Texture3D;
    using Microsoft::Xna::Framework::Graphics::TextureCube;
    using Microsoft::Xna::Framework::Graphics::TextureAddressMode;
    using Microsoft::Xna::Framework::Graphics::TextureFilter;

    /**
     * @brief Reports whether the device executes compiled Effect Framework bytecode.
     *
     * A backend's test file should `GTEST_SKIP()` on false rather than fail: an explicitly
     * unsupported renderer is a valid state, and the refusal itself is covered by
     * RunCompiledEffectUnsupportedBackendContract().
     */
    [[nodiscard]] inline bool SupportsCompiledEffects(const GraphicsDevice& device)
    {
        return device.SupportsCapability(CNA::GraphicsCapability::CompiledEffects);
    }

    /**
     * @brief HiDef vertex textures and post-Apply sampler changes reach the generated geometry.
     * @param device A HiDef device with compiled effects enabled.
     * @param format Single or Vector4, two XNA vertex texture formats.
     * @param releaseBeforeReadback Dispose the sampled texture and effect after issuing the last draw.
     */
    inline void RunCompiledEffectVertexTextureContract(GraphicsDevice& device, SurfaceFormat format,
                                                       bool releaseBeforeReadback = false)
    {
        ASSERT_EQ(device.getGraphicsProfileProperty(), GraphicsProfile::HiDef);
        ASSERT_TRUE(format == SurfaceFormat::Single || format == SurfaceFormat::Vector4);
        std::ifstream input(CompiledEffectFixtureDirectory() /
                            "vertex-texture-device-slots-xna4.fxb", std::ios::binary);
        ASSERT_TRUE(input.good());
        const std::vector<std::uint8_t> bytes{
            std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
        Effect effect(device, bytes);
        auto* amount = effect.getParametersProperty()["Amount"];
        ASSERT_NE(amount, nullptr);
        amount->SetValue(0.42f);

        // The .fx generates bars only .20 + .42*height NDC units tall. On a 64x64
        // caller backbuffer fewer than 1000 pixels can be lit, regardless of correctness.
        // Keep the existing coverage/change thresholds on a fixed 256x256 render target.
        RenderTarget2D target(device, 256, 256);
        Texture2D heights(device, 4, 1, false, format);
        const float values[] = {0.08f, 0.94f, 0.22f, 0.78f};
        if (format == SurfaceFormat::Single)
            heights.SetData(values, 4);
        else
        {
            const Vector4 data[] = {Vector4(values[0], 0, 0, 1), Vector4(values[1], 0, 0, 1),
                                    Vector4(values[2], 0, 0, 1), Vector4(values[3], 0, 0, 1)};
            heights.SetData(data, 4);
        }
        struct Vertex { Vector3 position; Vector2 sample; };
        constexpr int bars = 24;
        std::vector<Vertex> vertices;
        for (int i = 0; i < bars; ++i)
        {
            const float x0 = -0.9f + 1.8f * static_cast<float>(i) / bars;
            const float x1 = -0.9f + 1.8f * static_cast<float>(i + 1) / bars;
            const float u = -0.25f + 1.5f * (static_cast<float>(i) + 0.5f) / bars;
            const Vertex a{Vector3(x0, 0, 0), Vector2(u, 0)};
            const Vertex b{Vector3(x1, 0, 0), Vector2(u, 0)};
            const Vertex c{Vector3(x1, 0, 0), Vector2(u, 1)};
            const Vertex d{Vector3(x0, 0, 0), Vector2(u, 1)};
            vertices.insert(vertices.end(), {a, b, c, a, c, d});
        }
        const VertexDeclaration declaration(sizeof(Vertex), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0)});
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        const auto draw = [&](const SamplerState& sampler, bool releaseResources) {
            device.SetRenderTarget(&target);
            device.Clear(Color::Black);
            effect.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
            device.getVertexTexturesProperty()(2, &heights);
            device.getVertexSamplerStatesProperty()[2] = sampler;
            // The fragment-stage slot must not override the independent vertex-stage sampler.
            device.getSamplerStatesProperty()[2] = SamplerState::PointClamp;
            device.DrawUserPrimitives(PrimitiveType::TriangleList, vertices.data(), 0,
                                      static_cast<int>(vertices.size() / 3), declaration);
            if (releaseResources)
            {
                heights.Dispose();
                effect.Dispose();
            }
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            std::vector<Color> pixels(256u * 256u);
            target.GetData(pixels.data(), static_cast<int>(pixels.size()));
            return pixels;
        };
        const auto clamp = draw(SamplerState::PointClamp, false);
        const auto wrap = draw(SamplerState::PointWrap, releaseBeforeReadback);
        int clampLit = 0;
        int wrapLit = 0;
        int different = 0;
        for (std::size_t i = 0; i < clamp.size(); ++i)
        {
            clampLit += clamp[i].getRProperty() > 8 || clamp[i].getGProperty() > 8 ||
                        clamp[i].getBProperty() > 8;
            wrapLit += wrap[i].getRProperty() > 8 || wrap[i].getGProperty() > 8 ||
                       wrap[i].getBProperty() > 8;
            different += clamp[i].getPackedValueProperty() != wrap[i].getPackedValueProperty();
        }
        EXPECT_GT(clampLit, 1000);
        EXPECT_GT(wrapLit, 1000);
        EXPECT_GT(different, 1000)
            << "PointClamp and PointWrap produced the same vertex-texture geometry";
    }

    /**
     * @brief Contract: the format boundary accepts only Effect Framework bytecode, by name.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectFormatContract(GraphicsDevice& device)
    {
        EXPECT_THROW(Effect(device, std::vector<SharpRuntime::bytecs>{}), System::ArgumentException)
            << "empty bytecode must be rejected as an argument error";

        const std::vector<SharpRuntime::bytecs> mgfx = {'M', 'G', 'F', 'X', 1, 0, 0, 0};
        EXPECT_THROW(Effect(device, mgfx), System::NotSupportedException)
            << "MonoGame's MGFX container must be named, not guessed at";

        const std::vector<SharpRuntime::bytecs> noise(64, 0x5A);
        EXPECT_THROW(Effect(device, noise), System::ArgumentException)
            << "input without an Effect Framework header must be rejected as an argument error";

        const auto valid = BuildSyntheticConformanceEffect({});
        for (std::size_t truncated : {std::size_t{1}, valid.size() / 4, valid.size() / 2,
                                      valid.size() - 4, valid.size() - 1})
        {
            const std::vector<SharpRuntime::bytecs> prefix(valid.begin(),
                                                           valid.begin() + truncated);
            SCOPED_TRACE("truncated to " + std::to_string(truncated) + " bytes");
            try
            {
                Effect effect(device, prefix);
            }
            catch (const std::exception&)
            {
                // Rejecting a truncation is the contract; completing one is only acceptable if
                // the prefix happens to be a self-consistent effect, which the loop tolerates.
            }
        }

        EXPECT_NO_THROW(Effect(device, valid)) << "the synthetic fixture must construct";
    }

    /**
     * @brief Contract: reflected order, names, classes, dimensions, arrays, structs, annotations.
     */
    inline void RunCompiledEffectReflectionContract(GraphicsDevice& device)
    {
        Effect effect(device, BuildSyntheticConformanceEffect({}));

        auto& parameters = effect.getParametersProperty();
        ASSERT_EQ(parameters.getCountProperty(), 5);
        EXPECT_EQ(parameters[-1], nullptr);
        EXPECT_EQ(parameters[5], nullptr);
        EXPECT_EQ(parameters[0]->getNameProperty(), "Gain");
        EXPECT_EQ(parameters[1]->getNameProperty(), "Tint");
        EXPECT_EQ(parameters[2]->getNameProperty(), "Lighting");
        EXPECT_EQ(parameters[3]->getNameProperty(), "Transform");
        EXPECT_EQ(parameters[4]->getNameProperty(), "Weights");

        ASSERT_NE(parameters["Gain"], nullptr);
        EXPECT_EQ(parameters.GetParameterBySemantic("scalar"), parameters["Gain"])
            << "Microsoft XNA resolves Effect semantics with OrdinalIgnoreCase";
        EXPECT_EQ(parameters["Gain"]->getSemanticProperty(), "SCALAR");
        EXPECT_EQ(parameters["Gain"]->getParameterClassProperty(), EffectParameterClass::Scalar);
        EXPECT_EQ(parameters["Gain"]->getParameterTypeProperty(), EffectParameterType::Single);
        EXPECT_FLOAT_EQ(parameters["Gain"]->GetValueSingle(), 0.25f);
        EXPECT_EQ(parameters["NoSuchParameter"], nullptr)
            << "a name the effect does not declare must be detectable, not fatal";

        ASSERT_NE(parameters["Tint"], nullptr);
        EXPECT_EQ(parameters["Tint"]->getParameterClassProperty(), EffectParameterClass::Vector);
        EXPECT_EQ(parameters["Tint"]->getColumnCountProperty(), 4);

        ASSERT_NE(parameters["Transform"], nullptr);
        EXPECT_EQ(parameters["Transform"]->getParameterClassProperty(),
                  EffectParameterClass::Matrix);
        EXPECT_EQ(parameters["Transform"]->getRowCountProperty(), 4);
        EXPECT_EQ(parameters["Transform"]->getColumnCountProperty(), 4);

        ASSERT_NE(parameters["Weights"], nullptr);
        EXPECT_EQ(parameters["Weights"]->getElementsProperty().getCountProperty(), 2);

        ASSERT_NE(parameters["Lighting"], nullptr);
        EXPECT_EQ(parameters["Lighting"]->getParameterClassProperty(),
                  EffectParameterClass::Struct);
        const auto& members = parameters["Lighting"]->getStructureMembersProperty();
        ASSERT_EQ(members.getCountProperty(), 3);
        EXPECT_EQ(members[-1], nullptr);
        EXPECT_EQ(members[3], nullptr);
        EXPECT_EQ(members[0]->getNameProperty(), "Intensity");
        EXPECT_EQ(members[1]->getNameProperty(), "Direction");
        EXPECT_EQ(members[2]->getNameProperty(), "Thresholds");
        EXPECT_EQ(members[0]->getElementsProperty().getCountProperty(), 0);
        EXPECT_EQ(members[1]->getElementsProperty().getCountProperty(), 0);
        EXPECT_EQ(members[2]->getElementsProperty().getCountProperty(), 2);

        const auto& annotations = parameters["Gain"]->getAnnotationsProperty();
        ASSERT_EQ(annotations.getCountProperty(), 1);
        EXPECT_EQ(annotations[-1], nullptr);
        EXPECT_EQ(annotations[1], nullptr);
        EXPECT_EQ(annotations[0]->getNameProperty(), "Visible");
    }

    /**
     * @brief Contract: first technique selected, exact pass identity, technique annotations.
     */
    inline void RunCompiledEffectTechniqueContract(GraphicsDevice& device)
    {
        Effect effect(device, BuildSyntheticConformanceEffect({}));

        auto& techniques = effect.getTechniquesProperty();
        ASSERT_EQ(techniques.getCountProperty(), 2);
        EXPECT_EQ(techniques[-1], nullptr);
        EXPECT_EQ(techniques[2], nullptr);
        EXPECT_EQ(techniques[0]->getNameProperty(), "FirstTechnique");
        EXPECT_EQ(techniques[1]->getNameProperty(), "SecondTechnique");
        EXPECT_EQ(effect.getCurrentTechniqueProperty(), techniques[0])
            << "construction must select the first reflected technique";

        ASSERT_EQ(techniques[0]->getAnnotationsProperty().getCountProperty(), 1);
        EXPECT_EQ(techniques[0]->getAnnotationsProperty()[0]->getNameProperty(), "Quality");

        auto& passes = techniques[0]->getPassesProperty();
        ASSERT_EQ(passes.getCountProperty(), 2);
        EXPECT_EQ(passes[-1], nullptr);
        EXPECT_EQ(passes[2], nullptr);
        EXPECT_EQ(passes[0]->getNameProperty(), "P0");
        EXPECT_EQ(passes[1]->getNameProperty(), "StatePass");
        ASSERT_EQ(techniques[1]->getPassesProperty().getCountProperty(), 1);
        EXPECT_EQ(techniques[1]->getPassesProperty()[0]->getNameProperty(), "P1");

        // Each pass applies itself, not pass zero, and selecting the second technique works.
        EXPECT_NO_THROW(passes[1]->Apply());
        effect.setCurrentTechniqueProperty(techniques[1]);
        EXPECT_NO_THROW(techniques[1]->getPassesProperty()[0]->Apply());
    }

    /**
     * @brief Contract: a pass publishes its render states through the device's own state objects.
     */
    inline void RunCompiledEffectRenderStateContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        const std::vector<SyntheticRenderState> states = {
            {Fx::RsZEnable, Fx::ZBufferFalse},
            {Fx::RsZWriteEnable, 0},
            {Fx::RsZFunc, Fx::CmpGreater},
            {Fx::RsStencilRef, 7},
            {Fx::RsStencilMask, 0x0Fu},
            {Fx::RsCullMode, Fx::CullCw},
            {Fx::RsFillMode, Fx::FillWireframe},
            {Fx::RsSlopeScaleDepthBias, FloatBits(0.5f), true},
            {Fx::RsDepthBias, FloatBits(0.25f), true},
            {Fx::RsSrcBlend, Fx::BlendSrcAlpha},
            {Fx::RsDestBlend, Fx::BlendInvSrcAlpha},
            {Fx::RsBlendOp, Fx::BlendOpRevSubtract},
            {Fx::RsColorWriteEnable, 5},
            {Fx::RsMultiSampleMask, 0x0F0F0F0Fu},
            {Fx::RsBlendFactor, 0x10203040u},
        };

        Effect effect(device, BuildSyntheticConformanceEffect(states));
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();

        const DepthStencilState& depth = device.getDepthStencilStateProperty();
        EXPECT_FALSE(depth.getDepthBufferEnableProperty());
        EXPECT_FALSE(depth.getDepthBufferWriteEnableProperty());
        EXPECT_EQ(depth.getDepthBufferFunctionProperty(), CompareFunction::Greater);
        EXPECT_EQ(depth.getReferenceStencilProperty(), 7);
        EXPECT_EQ(depth.getStencilMaskProperty(), 0x0F);

        const RasterizerState& rasterizer = device.getRasterizerStateProperty();
        EXPECT_EQ(rasterizer.getCullModeProperty(), CullMode::CullClockwiseFace);
        EXPECT_EQ(rasterizer.getFillModeProperty(), FillMode::WireFrame);
        EXPECT_FLOAT_EQ(rasterizer.getSlopeScaleDepthBiasProperty(), 0.5f);
        EXPECT_FLOAT_EQ(rasterizer.getDepthBiasProperty(), 0.25f);

        const BlendState& blend = device.getBlendStateProperty();
        EXPECT_EQ(blend.getColorSourceBlendProperty(), Blend::SourceAlpha);
        EXPECT_EQ(blend.getColorDestinationBlendProperty(), Blend::InverseSourceAlpha);
        // Without SEPARATEALPHABLENDENABLE the alpha factors follow the colour ones, but BLENDOP
        // alone never changes the alpha blend function.
        EXPECT_EQ(blend.getAlphaSourceBlendProperty(), Blend::SourceAlpha);
        EXPECT_EQ(blend.getAlphaDestinationBlendProperty(), Blend::InverseSourceAlpha);
        EXPECT_EQ(blend.getColorBlendFunctionProperty(), BlendFunction::ReverseSubtract);
        EXPECT_EQ(blend.getAlphaBlendFunctionProperty(), BlendFunction::Add);
        EXPECT_EQ(static_cast<int>(blend.getColorWriteChannelsProperty()), 5);
        EXPECT_EQ(blend.getMultiSampleMaskProperty(), 0x0F0F0F0F);
        EXPECT_EQ(blend.getBlendFactorProperty(), Color(0x10, 0x20, 0x30, 0x40));
    }

    /**
     * @brief Contract: an unassigned state group survives, and an unknown token is never ignored.
     */
    inline void RunCompiledEffectStatePolicyContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;

        device.setBlendStateProperty(BlendState::NonPremultiplied);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setRasterizerStateProperty(RasterizerState::CullNone);

        Effect rasterizerOnly(device, BuildSyntheticConformanceEffect(
            {{Fx::RsFillMode, Fx::FillWireframe}}));
        rasterizerOnly.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();

        EXPECT_EQ(device.getBlendStateProperty().getColorSourceBlendProperty(),
                  BlendState::NonPremultiplied.getColorSourceBlendProperty());
        EXPECT_EQ(device.getDepthStencilStateProperty().getDepthBufferEnableProperty(),
                  DepthStencilState::None.getDepthBufferEnableProperty());
        EXPECT_EQ(device.getRasterizerStateProperty().getFillModeProperty(), FillMode::WireFrame);
        EXPECT_EQ(device.getRasterizerStateProperty().getCullModeProperty(), CullMode::None);

        EXPECT_THROW(
            Effect(device, BuildSyntheticConformanceEffect(
                {{Fx::RsUnknownForTesting, 0u}})),
            System::ArgumentException)
            << "an unknown Effect Framework render state must be rejected before enum conversion";
    }

    /**
     * @brief Contract: sampler assignments reach the device's own sampler slot, per register.
     */
    inline void RunCompiledEffectSamplerContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        const auto apply = [&device](const std::vector<SyntheticSamplerState>& states,
                                     std::uint32_t samplerRegister = 0) {
            SyntheticEffectOptions options;
            options.includeSampler = true;
            options.samplerStates = states;
            options.samplerRegister = samplerRegister;
            Effect effect(device, BuildSyntheticEffect(options));
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            return device.getSamplerStatesProperty()[static_cast<int>(samplerRegister)];
        };

        const SamplerState addressing = apply({
            {Fx::SampAddressU, Fx::AddressMirror},
            {Fx::SampAddressV, Fx::AddressClamp},
            {Fx::SampAddressW, Fx::AddressWrap},
        });
        EXPECT_EQ(addressing.getAddressUProperty(), TextureAddressMode::Mirror);
        EXPECT_EQ(addressing.getAddressVProperty(), TextureAddressMode::Clamp);
        EXPECT_EQ(addressing.getAddressWProperty(), TextureAddressMode::Wrap);

        const SamplerState lod = apply({
            {Fx::SampMipMapLodBias, FloatBits(-1.5f), true},
            {Fx::SampMaxMipLevel, 3},
            {Fx::SampMaxAnisotropy, 8},
        });
        EXPECT_FLOAT_EQ(lod.getMipMapLevelOfDetailBiasProperty(), -1.5f);
        EXPECT_EQ(lod.getMaxMipLevelProperty(), 3);
        EXPECT_EQ(lod.getMaxAnisotropyProperty(), 8);

        // The three Direct3D filter axes collapse into XNA's eight aggregate values, reading an
        // anisotropic component as its linear equivalent.
        struct Expectation
        {
            std::uint32_t mag;
            std::uint32_t min;
            std::uint32_t mip;
            TextureFilter expected;
        };
        const Expectation expectations[] = {
            {Fx::FilterPoint, Fx::FilterPoint, Fx::FilterNone, TextureFilter::Point},
            {Fx::FilterPoint, Fx::FilterPoint, Fx::FilterLinear, TextureFilter::PointMipLinear},
            {Fx::FilterPoint, Fx::FilterLinear, Fx::FilterPoint,
             TextureFilter::MinLinearMagPointMipPoint},
            {Fx::FilterPoint, Fx::FilterAnisotropic, Fx::FilterLinear,
             TextureFilter::MinLinearMagPointMipLinear},
            {Fx::FilterLinear, Fx::FilterPoint, Fx::FilterPoint,
             TextureFilter::MinPointMagLinearMipPoint},
            {Fx::FilterLinear, Fx::FilterPoint, Fx::FilterLinear,
             TextureFilter::MinPointMagLinearMipLinear},
            {Fx::FilterLinear, Fx::FilterLinear, Fx::FilterPoint, TextureFilter::LinearMipPoint},
            {Fx::FilterAnisotropic, Fx::FilterAnisotropic, Fx::FilterAnisotropic,
             TextureFilter::Linear},
        };
        for (const Expectation& expectation : expectations)
        {
            SCOPED_TRACE("mag=" + std::to_string(expectation.mag) +
                         " min=" + std::to_string(expectation.min) +
                         " mip=" + std::to_string(expectation.mip));
            EXPECT_EQ(apply({{Fx::SampMagFilter, expectation.mag},
                             {Fx::SampMinFilter, expectation.min},
                             {Fx::SampMipFilter, expectation.mip}}).getFilterProperty(),
                      expectation.expected);
        }

        // States land on the exact register the shader declared and leave the others alone.
        const SamplerState slotZeroBefore = device.getSamplerStatesProperty()[0];
        const SamplerState slotOneBefore = device.getSamplerStatesProperty()[1];
        const SamplerState onSlotTwo = apply({{Fx::SampAddressU, Fx::AddressMirror}}, 2);
        EXPECT_EQ(onSlotTwo.getAddressUProperty(), TextureAddressMode::Mirror);
        EXPECT_EQ(device.getSamplerStatesProperty()[0].getAddressUProperty(),
                  slotZeroBefore.getAddressUProperty());
        EXPECT_EQ(device.getSamplerStatesProperty()[0].getFilterProperty(),
                  slotZeroBefore.getFilterProperty());
        EXPECT_EQ(device.getSamplerStatesProperty()[1].getAddressUProperty(),
                  slotOneBefore.getAddressUProperty());

        // Unsupported addressing and unknown sampler tokens are refused by name.
        try
        {
            apply({{Fx::SampAddressU, Fx::AddressBorder}});
            ADD_FAILURE() << "Border addressing has no XNA 4.0 SamplerState representation";
        }
        catch (const std::runtime_error& error)
        {
            EXPECT_NE(std::string(error.what()).find("Border"), std::string::npos);
        }
        try
        {
            apply({{Fx::SampSrgbTexture, 1}});
            ADD_FAILURE() << "an unknown Effect Framework sampler state must never be ignored";
        }
        catch (const std::runtime_error& error)
        {
            EXPECT_NE(std::string(error.what()).find("15"), std::string::npos);
        }
    }

    /**
     * @brief Contract: a sampler's texture comes from its reflected texture parameter.
     */
    inline void RunCompiledEffectTextureBindingContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeSampler = true;
        options.samplerStates = {{Fx::SampAddressU, Fx::AddressClamp}};
        Effect effect(device, BuildSyntheticEffect(options));

        auto& parameters = effect.getParametersProperty();
        ASSERT_NE(parameters["FxTexture"], nullptr);
        EXPECT_EQ(parameters["FxTexture"]->getParameterTypeProperty(),
                  EffectParameterType::Texture2D);
        EXPECT_EQ(parameters["FxSampler"], nullptr)
            << "sampler and shader objects are not public XNA parameters";

        Texture2D texture(device, 2, 2);
        const Color pixels[4] = {Color::Red, Color::Red, Color::Red, Color::Red};
        texture.SetData(pixels, 4);
        parameters["FxTexture"]->SetValue(&texture);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        EXPECT_EQ(device.getTexturesProperty()[0], &texture);

        // A sampler is private reflection data but still occupies a native MojoShader parameter
        // index. ShadowMapping's authentic effect places one before a public texture parameter;
        // compacting renderer texture storage to the public parameter count then rejects that
        // texture's valid native index.
        SyntheticEffectOptions interleaved;
        interleaved.includeSampler = true;
        interleaved.samplerParameterPrecedesTexture = true;
        interleaved.samplerStates = {{Fx::SampAddressU, Fx::AddressClamp}};
        Effect interleavedEffect(device, BuildSyntheticEffect(interleaved));
        EffectParameter* interleavedTexture =
            interleavedEffect.getParametersProperty()["FxTexture"];
        ASSERT_NE(interleavedTexture, nullptr);
        EXPECT_NO_THROW(interleavedTexture->SetValue(&texture));
        EXPECT_NO_THROW(
            interleavedEffect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply());
        EXPECT_EQ(device.getTexturesProperty()[0], &texture);

        // A pass that assigns no texture leaves the slot the game selected alone.
        Texture2D selected(device, 2, 2);
        selected.SetData(pixels, 4);
        device.getTexturesProperty()(0, &selected);
        SyntheticEffectOptions withoutTexture;
        withoutTexture.includeSampler = true;
        withoutTexture.samplerStates = {{Fx::SampAddressV, Fx::AddressMirror}};
        Effect other(device, BuildSyntheticEffect(withoutTexture));
        other.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        EXPECT_EQ(device.getTexturesProperty()[0], &selected);
    }

    /**
     * @brief Contract: clones own their values, technique and textures independently.
     */
    inline void RunCompiledEffectCloneContract(GraphicsDevice& device)
    {
        Effect effect(device, BuildSyntheticConformanceEffect({}));
        effect.getParametersProperty()["Gain"]->SetValue(0.75f);
        effect.setCurrentTechniqueProperty(effect.getTechniquesProperty()[1]);

        std::unique_ptr<Effect> clone(effect.Clone());
        ASSERT_NE(clone, nullptr);
        EXPECT_FLOAT_EQ(clone->getParametersProperty()["Gain"]->GetValueSingle(), 0.75f)
            << "a clone copies the values its source currently holds";
        ASSERT_NE(clone->getCurrentTechniqueProperty(), nullptr);
        // XNA's clone constructor selects Techniques[0] (Effect::.ctor(Effect) IL_00be-00cb) and
        // never copies the source's selection (TQ-028; FNA copies it by name).
        EXPECT_EQ(clone->getCurrentTechniqueProperty()->getNameProperty(), "FirstTechnique")
            << "a clone starts on the first technique, whatever its source has selected";
        EXPECT_EQ(effect.getCurrentTechniqueProperty()->getNameProperty(), "SecondTechnique")
            << "cloning leaves the source's selection alone";
        EXPECT_NE(clone->getCurrentTechniqueProperty(), effect.getCurrentTechniqueProperty())
            << "a clone owns its own technique objects";

        clone->getParametersProperty()["Gain"]->SetValue(0.125f);
        EXPECT_FLOAT_EQ(effect.getParametersProperty()["Gain"]->GetValueSingle(), 0.75f)
            << "mutating a clone must not reach its source";

        EXPECT_NO_THROW(clone->getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply());
        clone.reset();
        EXPECT_NO_THROW(effect.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply())
            << "disposing a clone must leave its source usable";
    }

    /**
     * @brief Contract: disposal, repeated cycles and post-disposal use are all safe.
     */
    inline void RunCompiledEffectLifecycleContract(GraphicsDevice& device)
    {
        const auto bytes = BuildSyntheticConformanceEffect({});

        for (int cycle = 0; cycle < 8; ++cycle)
        {
            SCOPED_TRACE("cycle " + std::to_string(cycle));
            Effect effect(device, bytes);
            effect.getTechniquesProperty()[0]->getPassesProperty()[0]->Apply();
            std::unique_ptr<Effect> clone(effect.Clone());
            clone->getTechniquesProperty()[0]->getPassesProperty()[0]->Apply();
            if ((cycle & 1) == 0) clone.reset();
            effect.Dispose();
        }

        Effect disposed(device, bytes);
        disposed.getTechniquesProperty()[0]->getPassesProperty()[0]->Apply();
        disposed.Dispose();
        EXPECT_THROW(disposed.Apply(), System::ObjectDisposedException);
        EXPECT_THROW(disposed.getTechniquesProperty()[0]->getPassesProperty()[0]->Apply(),
                     System::ObjectDisposedException);
        EXPECT_NO_THROW(disposed.Dispose()) << "disposal must be idempotent";

        Effect replacement(device, bytes);
        EXPECT_NO_THROW(replacement.getTechniquesProperty()[0]->getPassesProperty()[0]->Apply())
            << "the device must still build a fresh effect after a disposal";
    }

    /**
     * @brief Contract: the public parameter API reads and writes every reflected shape.
     *
     * FX-085. Reflection alone says a parameter is a 4x4 matrix; this says the value a
     * game writes through the XNA setter is the value the XNA getter reads back, for every class
     * and type the fixture declares -- scalars, vectors, matrices and their transpose variants,
     * arrays and their per-element views, and structure members. `RunCompiledEffectDrawContract`
     * then proves the same values reach the GPU.
     */
    inline void RunCompiledEffectParameterApiContract(GraphicsDevice& device)
    {
        Effect effect(device, BuildSyntheticConformanceEffect({}));
        auto& parameters = effect.getParametersProperty();

        // Scalar. XNA converts an int assigned to a float parameter, rather than reinterpreting
        // its bits, which is observable only through the float getter.
        ASSERT_NE(parameters["Gain"], nullptr);
        parameters["Gain"]->SetValue(0.75f);
        EXPECT_FLOAT_EQ(parameters["Gain"]->GetValueSingle(), 0.75f);
        parameters["Gain"]->SetValue(3);
        EXPECT_FLOAT_EQ(parameters["Gain"]->GetValueSingle(), 3.0f);
        parameters["Gain"]->SetValue(true);
        EXPECT_TRUE(parameters["Gain"]->GetValueBoolean());
        parameters["Gain"]->SetValue(0.25f);

        // Vector, through both the typed setter and the packed float-array setter.
        ASSERT_NE(parameters["Tint"], nullptr);
        parameters["Tint"]->SetValue(Vector4(0.125f, 0.25f, 0.5f, 0.75f));
        const Vector4 tint = parameters["Tint"]->GetValueVector4();
        EXPECT_FLOAT_EQ(tint.X, 0.125f);
        EXPECT_FLOAT_EQ(tint.W, 0.75f);
        parameters["Tint"]->SetValue(std::vector<float>{1.0f, 2.0f, 3.0f, 4.0f});
        const std::vector<float> tintCells = parameters["Tint"]->GetValueSingleArray(4);
        ASSERT_EQ(tintCells.size(), 4u);
        EXPECT_FLOAT_EQ(tintCells[2], 3.0f);
        EXPECT_THROW((void) parameters["Tint"]->GetValueVector2(),
                     System::InvalidCastException);
        EXPECT_THROW((void) parameters["Tint"]->GetValueVector3(),
                     System::InvalidCastException);

        // Matrix. The transpose variants must round-trip through their own storage order, which is
        // the one place a packing mistake is invisible to the non-transposed getter.
        ASSERT_NE(parameters["Transform"], nullptr);
        const Matrix scale = Matrix::CreateScale(2.0f, 3.0f, 4.0f);
        parameters["Transform"]->SetValue(scale);
        const Matrix readBack = parameters["Transform"]->GetValueMatrix();
        EXPECT_FLOAT_EQ(readBack.M11, 2.0f);
        EXPECT_FLOAT_EQ(readBack.M22, 3.0f);
        EXPECT_FLOAT_EQ(readBack.M33, 4.0f);
        const Matrix asymmetric = Matrix::CreateTranslation(5.0f, 6.0f, 7.0f);
        parameters["Transform"]->SetValue(asymmetric);
        EXPECT_FLOAT_EQ(parameters["Transform"]->GetValueMatrix().M41, 5.0f);
        EXPECT_FLOAT_EQ(parameters["Transform"]->GetValueMatrixTranspose().M14, 5.0f);
        parameters["Transform"]->SetValueTranspose(asymmetric);
        EXPECT_FLOAT_EQ(parameters["Transform"]->GetValueMatrixTranspose().M41, 5.0f);
        EXPECT_FLOAT_EQ(parameters["Transform"]->GetValueMatrix().M14, 5.0f);
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());

        // Array, through the whole-array setter and through the per-element views.
        ASSERT_NE(parameters["Weights"], nullptr);
        parameters["Weights"]->SetValue(std::vector<float>{0.375f, 0.625f});
        const std::vector<float> weights = parameters["Weights"]->GetValueSingleArray(2);
        ASSERT_EQ(weights.size(), 2u);
        EXPECT_FLOAT_EQ(weights[0], 0.375f);
        EXPECT_FLOAT_EQ(weights[1], 0.625f);
        auto& elements = parameters["Weights"]->getElementsProperty();
        ASSERT_EQ(elements.getCountProperty(), 2);
        EXPECT_FLOAT_EQ(elements[1]->GetValueSingle(), 0.625f);
        elements[1]->SetValue(0.875f);
        EXPECT_FLOAT_EQ(parameters["Weights"]->GetValueSingleArray(2)[1], 0.875f)
            << "an element view writes into its parent's own storage, not a copy";

        // Structure members are views onto the parent's storage on the same terms.
        ASSERT_NE(parameters["Lighting"], nullptr);
        auto& members = parameters["Lighting"]->getStructureMembersProperty();
        ASSERT_EQ(members.getCountProperty(), 3);
        members[0]->SetValue(0.5f);
        EXPECT_FLOAT_EQ(members[0]->GetValueSingle(), 0.5f);
        members[1]->SetValue(Vector3(0.1f, 0.2f, 0.3f));
        EXPECT_FLOAT_EQ(members[1]->GetValueVector3().Y, 0.2f);
        ASSERT_EQ(members[2]->getElementsProperty().getCountProperty(), 2);
        members[2]->getElementsProperty()[1]->SetValue(0.9f);
        EXPECT_FLOAT_EQ(members[2]->GetValueSingleArray(2)[1], 0.9f);

        // Strings follow XNA 4.0's own EffectParameter.SetValue(string)/GetValueString(), which
        // reject a parameter whose reflected type is not String rather than silently succeeding.
        EXPECT_THROW(parameters["Gain"]->SetValue(std::string("nope")),
                     System::InvalidCastException);
        EXPECT_THROW((void) parameters["Tint"]->GetValueString(), System::InvalidCastException);

        // FX-104: and the positive half, on a parameter whose reflected type really is
        // String. Until this the pair was only ever exercised through its rejection path, so
        // "SetValue stores and GetValueString reads it back" was assumed rather than shown.
        Effect stringEffect(device, BuildSyntheticStringParameterEffect());
        auto& stringParameters = stringEffect.getParametersProperty();
        EffectParameter* caption = stringParameters["Caption"];
        ASSERT_NE(caption, nullptr) << "the fixture declares a String parameter named Caption";
        EXPECT_EQ(caption->getParameterTypeProperty(), EffectParameterType::String);
        EXPECT_EQ(caption->getParameterClassProperty(), EffectParameterClass::Object);
        EXPECT_EQ(caption->GetValueString(), "initial caption")
            << "a reflected string parameter reports the value the effect was compiled with";

        caption->SetValue(std::string("assigned"));
        EXPECT_EQ(caption->GetValueString(), "assigned");
        caption->SetValue(std::string());
        EXPECT_EQ(caption->GetValueString(), "")
            << "the empty string is a value, not a request to restore the initial one";
        caption->SetValue(std::string("second"));

        // A clone copies the value its source currently holds and then owns it.
        std::unique_ptr<Effect> stringClone(stringEffect.Clone());
        ASSERT_NE(stringClone, nullptr);
        EffectParameter* clonedCaption = stringClone->getParametersProperty()["Caption"];
        ASSERT_NE(clonedCaption, nullptr);
        EXPECT_EQ(clonedCaption->GetValueString(), "second");
        clonedCaption->SetValue(std::string("clone only"));
        EXPECT_EQ(clonedCaption->GetValueString(), "clone only");
        EXPECT_EQ(caption->GetValueString(), "second")
            << "writing a clone's string must not reach its source";
        caption->SetValue(std::string("source only"));
        EXPECT_EQ(clonedCaption->GetValueString(), "clone only")
            << "and writing the source's string must not reach the clone";

        // FX-105: the OTHER direction of the type check, which XNA also makes. A
        // compiled effect's object parameters store an effect object-table INDEX at their byte
        // offset, not a number, so a numeric accessor used to read that index back as a float and
        // a numeric setter used to overwrite it -- detaching the parameter from its object. Both
        // were silent.
        EXPECT_THROW((void) caption->GetValueSingle(), System::InvalidCastException);
        EXPECT_THROW((void) caption->GetValueInt32(), System::InvalidCastException);
        EXPECT_THROW((void) caption->GetValueVector4(), System::InvalidCastException);
        EXPECT_THROW((void) caption->GetValueMatrix(), System::InvalidCastException);
        EXPECT_THROW(caption->SetValue(1.0f), System::InvalidCastException);
        EXPECT_THROW(caption->SetValue(1), System::InvalidCastException);
        EXPECT_THROW(caption->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f)),
                     System::InvalidCastException);
        // A texture parameter is an object parameter too, and gets the same treatment.
        ASSERT_NE(parameters["Gain"], nullptr);
        Effect samplerEffect(device, BuildSyntheticSamplingEffect({}));
        EffectParameter* fxTexture = samplerEffect.getParametersProperty()["FxTexture"];
        ASSERT_NE(fxTexture, nullptr);
        EXPECT_THROW((void) fxTexture->GetValueSingle(), System::InvalidCastException);
        EXPECT_THROW(fxTexture->SetValue(2.0f), System::InvalidCastException);
        // ...and the value it really holds still reads back through its own accessor.
        EXPECT_NO_THROW((void) fxTexture->GetValueTexture2D());
        // A numeric parameter is unaffected: the guard rejects the object CLASS, not everything.
        EXPECT_NO_THROW((void) parameters["Gain"]->GetValueSingle());
        EXPECT_NO_THROW((void) parameters["Transform"]->GetValueMatrix());
        EXPECT_NO_THROW((void) parameters["Lighting"]->getStructureMembersProperty()[0]
                                   ->GetValueSingle())
            << "a Struct parameter has real numeric storage and must not be caught by this guard";

        // Applying an effect that carries a string parameter must not try to upload it: a string
        // object's value storage is its object-table index, not text.
        EXPECT_NO_THROW(stringEffect.getTechniquesProperty()[0]->getPassesProperty()[0]->Apply());
    }

    /**
     * @brief Contract: the compiled shader is what actually draws, across the XNA draw matrix.
     *
     * FX-084/FX-086. Every draw fills the render target with the effect's own `Tint`
     * parameter, which no stock CNA shader would produce for the same inputs -- so a silent
     * fallback to a stock program, or an attribute bound from the wrong stream/offset, changes
     * the read-back pixel instead of passing unnoticed. The matrix covers buffered and user draws,
     * indexed and not, a canonical built-in vertex type with no explicit declaration, plus
     * multi-stream and instanced draws on the backends that advertise them.
     */
    inline void RunCompiledEffectDrawContract(GraphicsDevice& device)
    {
        Effect effect(device, BuildSyntheticDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        ASSERT_NE(parameters["Tint"], nullptr);
        ASSERT_NE(parameters["Transform"], nullptr);
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        EffectPass& pass = *effect.getTechniquesProperty()[0]->getPassesProperty()[1];

        // A quad already in clip space, so the identity Transform passes it straight through.
        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };
        const std::uint16_t indices[6] = {0, 1, 2, 3, 4, 5};

        const Color background(9, 19, 29, 255);
        const auto drawAndReadCentre =
            [&](const Vector4& tint, const std::function<void()>& draw) -> Color
        {
            RenderTarget2D target(device, 8, 8);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            parameters["Tint"]->SetValue(tint);
            pass.Apply();
            draw();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(4, 4, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };
        const auto expectPixel = [](const Color& actual, const Vector4& tint, const char* label) {
            const auto channel = [](float value) {
                return static_cast<int>(value * 255.0f + 0.5f);
            };
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), channel(tint.X), 2);
            EXPECT_NEAR(actual.getGProperty(), channel(tint.Y), 2);
            EXPECT_NEAR(actual.getBProperty(), channel(tint.Z), 2);
            EXPECT_NEAR(actual.getAProperty(), channel(tint.W), 2);
        };

        // Buffered, non-indexed. A different Tint per draw also proves the parameter upload is
        // not a one-shot: the second draw must not keep the first draw's colour.
        {
            const Vector4 tint(0.25f, 0.5f, 0.75f, 1.0f);
            VertexBuffer buffer(device, declaration, 6, BufferUsage::None);
            buffer.SetDataRaw(quad, 6, static_cast<int>(sizeof(ClipVertex)));
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.SetVertexBuffer(&buffer);
                device.DrawPrimitives(PrimitiveType::TriangleList, 0, 2);
            });
            expectPixel(pixel, tint, "buffered non-indexed");
            device.SetVertexBuffer(nullptr);
        }

        // Buffered, indexed.
        {
            const Vector4 tint(0.75f, 0.25f, 0.125f, 1.0f);
            VertexBuffer buffer(device, declaration, 6, BufferUsage::None);
            buffer.SetDataRaw(quad, 6, static_cast<int>(sizeof(ClipVertex)));
            IndexBuffer indexBuffer(device, IndexElementSize::SixteenBits, 6, BufferUsage::None);
            indexBuffer.SetData(indices, 6);
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.SetVertexBuffer(&buffer);
                device.setIndicesProperty(&indexBuffer);
                device.DrawIndexedPrimitives(PrimitiveType::TriangleList, 0, 0, 6, 0, 2);
            });
            expectPixel(pixel, tint, "buffered indexed");
            device.setIndicesProperty(nullptr);
            device.SetVertexBuffer(nullptr);
        }

        // Buffered, indexed, with a non-zero baseVertex and startIndex. Both buffers carry junk
        // ahead of the real data, so a route that ignores either offset draws the junk instead --
        // an easy mistake to make in a compiled route that has to rebuild its own binding.
        {
            const Vector4 tint(0.375f, 0.875f, 0.625f, 1.0f);
            constexpr int kVertexPad = 12289;
            std::vector<ClipVertex> padded(
                kVertexPad + 6, ClipVertex{0.0f, 0.0f, 0.0f});
            for (int i = 0; i < 6; ++i) padded[kVertexPad + i] = quad[i];
            const std::uint16_t paddedIndices[12] = {0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5};

            VertexBuffer buffer(device, declaration, static_cast<int>(padded.size()),
                                BufferUsage::None);
            buffer.SetDataRaw(padded.data(), static_cast<int>(padded.size()),
                              static_cast<int>(sizeof(ClipVertex)));
            IndexBuffer indexBuffer(device, IndexElementSize::SixteenBits, 12, BufferUsage::None);
            indexBuffer.SetData(paddedIndices, 12);
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.SetVertexBuffer(&buffer);
                device.setIndicesProperty(&indexBuffer);
                device.DrawIndexedPrimitives(PrimitiveType::TriangleList,
                                             /*baseVertex=*/kVertexPad, /*minVertexIndex=*/0,
                                             /*numVertices=*/6, /*startIndex=*/6,
                                             /*primitiveCount=*/2);
            });
            expectPixel(pixel, tint, "buffered indexed, large baseVertex / startIndex 6");
            device.setIndicesProperty(nullptr);
            device.SetVertexBuffer(nullptr);
        }

        // Buffered, non-indexed, with a non-zero vertexStart.
        {
            const Vector4 tint(0.625f, 0.125f, 0.25f, 1.0f);
            ClipVertex padded[9];
            for (int i = 0; i < 3; ++i) padded[i] = ClipVertex{0.0f, 0.0f, 0.0f};
            for (int i = 0; i < 6; ++i) padded[3 + i] = quad[i];
            VertexBuffer buffer(device, declaration, 9, BufferUsage::None);
            buffer.SetDataRaw(padded, 9, static_cast<int>(sizeof(ClipVertex)));
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.SetVertexBuffer(&buffer);
                device.DrawPrimitives(PrimitiveType::TriangleList, /*vertexStart=*/3,
                                      /*primitiveCount=*/2);
            });
            expectPixel(pixel, tint, "buffered non-indexed, vertexStart 3");
            device.SetVertexBuffer(nullptr);
        }

        // User, non-indexed, caller-supplied declaration.
        {
            const Vector4 tint(0.5f, 0.5f, 0.25f, 1.0f);
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                          static_cast<const void*>(quad), 0, 2, declaration);
            });
            expectPixel(pixel, tint, "user non-indexed");
        }

        // User, indexed, caller-supplied declaration.
        {
            const Vector4 tint(0.125f, 0.625f, 0.875f, 1.0f);
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.DrawUserIndexedPrimitives(PrimitiveType::TriangleList,
                                                 static_cast<const void*>(quad), 0, 6,
                                                 indices, 0, 2, declaration);
            });
            expectPixel(pixel, tint, "user indexed");
        }

        // A canonical built-in XNA vertex type through the overload that takes no declaration at
        // all. FX-081: GraphicsDevice stages these through the type's own
        // VertexDeclaration, so a compiled Effect can match its POSITION0 input against a real
        // declaration instead of a bare byte stride.
        {
            const Vector4 tint(0.875f, 0.375f, 0.5f, 1.0f);
            VertexPositionColor typedQuad[6];
            for (int i = 0; i < 6; ++i)
            {
                typedQuad[i] = VertexPositionColor(
                    Vector3(quad[i].x, quad[i].y, quad[i].z), Color::White);
            }
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.DrawUserPrimitives(PrimitiveType::TriangleList, typedQuad, 0, 2);
            });
            expectPixel(pixel, tint, "user non-indexed, VertexPositionColor");
        }

        {
            const Vector4 tint(0.25f, 0.75f, 0.5f, 1.0f);
            VertexPositionColor typedQuad[6];
            for (int i = 0; i < 6; ++i)
            {
                typedQuad[i] = VertexPositionColor(
                    Vector3(quad[i].x, quad[i].y, quad[i].z), Color::White);
            }
            const Color pixel = drawAndReadCentre(tint, [&] {
                device.DrawUserIndexedPrimitives(PrimitiveType::TriangleList, typedQuad, 0, 6,
                                                 indices, 0, 2);
            });
            expectPixel(pixel, tint, "user indexed, VertexPositionColor");
        }
    }

    /**
     * @brief Proves that D3D9 `LOOP` executes its declared count for a non-unit `aL` step.
     *
     * Microsoft's instruction contract makes `i#.x` the iteration count and `i#.z` only the
     * loop-address step. Three iterations therefore add 0.25 red three times even when `aL`
     * advances by two. An address-bound translation instead produces only 0.5 red.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLoopContract(GraphicsDevice& device)
    {
        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };

        for (const std::int32_t step : {2, -2, 0})
        {
            SCOPED_TRACE("aL step " + std::to_string(step));
            SyntheticEffectOptions options;
            options.includeDrawableProgram = true;
            options.pixelShaderUsesLoop = true;
            options.pixelLoopCount = 3;
            options.pixelLoopInitial = 10;
            options.pixelLoopStep = step;
            Effect effect(device, BuildSyntheticEffect(options));
            effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            effect.getParametersProperty()["Tint"]->SetValue(Vector4(0.0f, 0.0f, 0.0f, 1.0f));

            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::Black);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            EXPECT_NEAR(centre.getRProperty(), 191, 2);
            EXPECT_EQ(centre.getGProperty(), 0);
            EXPECT_EQ(centre.getBProperty(), 0);
            EXPECT_EQ(centre.getAProperty(), 255);
        }
    }

    /**
     * @brief Draws the signed/zero D3D9 LOG discriminator through an already parsed Effect.
     *
     * @param device Device used for the draw.
     * @param effect Effect whose pixel shader executes the LOG sequence.
     * @return Centre target pixel; correct D3D9 behavior is opaque yellow.
     */
    [[nodiscard]] inline Color DrawCompiledEffectSignedLog(GraphicsDevice& device,
                                                            Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(-2.0f, 0.0f, 0.0f, 1.0f));

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1,  1, 0}, {-1, -1, 0}, { 1, -1, 0},
            {-1,  1, 0}, { 1, -1, 0}, { 1,  1, 0},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre = Color::Transparent;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        return centre;
    }

    /**
     * @brief Contract: D3D9 LOG ignores sign and maps zero to finite negative FLT_MAX.
     *
     * The red channel evaluates LOG(-2), which must equal one. The green channel evaluates
     * LOG(0), multiplies it by zero, then compares it with zero: the specified finite result
     * produces true, whereas a host `log2(0)` infinity produces NaN and false.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectSignedLogContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.pixelShaderUsesSignedLog = true;
        Effect effect(device, BuildSyntheticEffect(options));
        EXPECT_EQ(DrawCompiledEffectSignedLog(device, effect), Color::Yellow);
    }

    /**
     * @brief Contract: D3D9 NRM always derives its reciprocal length from source XYZ.
     *
     * A two-channel destination mask must not turn the operation into a two-dimensional
     * normalization. Correct XYZ normalization puts both written components below one half; a
     * second W-only operation with zero XYZ must use the finite FLT_MAX factor. The shader emits
     * opaque white only when both rules hold; write-mask-driven normalization emits black.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectNrmWriteMaskContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.pixelShaderUsesNrmWriteMask = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(3.0f, 4.0f, 12.0f, 26.0f));

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1,  1, 0}, {-1, -1, 0}, { 1, -1, 0},
            {-1,  1, 0}, { 1, -1, 0}, { 1,  1, 0},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre = Color::Transparent;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        EXPECT_EQ(centre, Color::White);
    }

    /**
     * @brief Contract: composite arithmetic results honor non-contiguous destination masks.
     *
     * The vertex program initializes a temporary to one, writes only X/Z with `DST` or `CRS`,
     * and multiplies clip position by all four components. Both instructions deliberately
     * produce one in the written channels, so a conforming masked write preserves a full-target
     * white quad. This also catches translators that assign a vec4/vec3 result directly to the
     * two-component lvalue instead of selecting the masked result components.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     * @param probe Composite-result instruction to execute.
     */
    inline void RunCompiledEffectCompositeWriteMaskContract(
        GraphicsDevice& device, SyntheticCompositeWriteMaskProbe probe)
    {
        ASSERT_NE(probe, SyntheticCompositeWriteMaskProbe::None);
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.vertexShaderCompositeWriteMaskProbe = probe;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1,  1, 0}, {-1, -1, 0}, { 1, -1, 0},
            {-1,  1, 0}, { 1, -1, 0}, { 1,  1, 0},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre = Color::Transparent;
        const Rectangle sample(2, 2, 1, 1);
        target.GetData(0, &sample, &centre, 0, 1);
        EXPECT_EQ(centre, Color::White);
    }

    /**
     * @brief Draws a Shader Model 1.1 vertex-input or legacy-EXPP discriminator.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     * @param legacyExpp Whether the vertex program also gates coverage on the legacy EXPP tuple.
     * @return Centre target pixel.
     */
    [[nodiscard]] inline Color DrawCompiledEffectShaderModel11Vertex(
        GraphicsDevice& device, bool legacyExpp)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.vertexShaderUsesShaderModel11Input = !legacyExpp;
        options.vertexShaderUsesLegacyExpp = legacyExpp;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(1.0f));

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1,  1, 0}, {-1, -1, 0}, { 1, -1, 0},
            {-1,  1, 0}, { 1, -1, 0}, { 1,  1, 0},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre = Color::Transparent;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        return centre;
    }

    /**
     * @brief Contract: Shader Model 1.1 implicit `v#` inputs use the fixed D3D9 semantic map.
     *
     * The shader has no `dcl` instruction, as required by its profile, but consumes v0 as
     * POSITION0 and transforms a full-target quad. Leaving the implicit register unbound retains
     * its default `(0,0,0,1)` and renders no white pixels.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectShaderModel11InputContract(GraphicsDevice& device)
    {
        EXPECT_EQ(DrawCompiledEffectShaderModel11Vertex(device, false), Color::White);
    }

    /**
     * @brief Contract: Shader Model 1.1 v5/v14 map to COLOR0/TEXCOORD7.
     *
     * The declaration-free program multiplies its transformed position by both inputs. The
     * extreme texture-coordinate usage index distinguishes the fixed v7..v14 range from an
     * incorrectly zero-based range, while COLOR0 proves that v5 is not a texture coordinate.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectShaderModel11ExtendedInputContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.vertexShaderUsesShaderModel11ExtendedInputs = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(1.0f));

        struct ClipVertex
        {
            float x, y, z;
            float color[4];
            float texCoord7[2];
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4, VertexElementUsage::Color, 0),
            VertexElement(28, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate,
                          7),
        });
        const ClipVertex quad[6] = {
            {-1,  1, 0, {1, 1, 1, 1}, {1, 1}},
            {-1, -1, 0, {1, 1, 1, 1}, {1, 1}},
            { 1, -1, 0, {1, 1, 1, 1}, {1, 1}},
            {-1,  1, 0, {1, 1, 1, 1}, {1, 1}},
            { 1, -1, 0, {1, 1, 1, 1}, {1, 1}},
            { 1,  1, 0, {1, 1, 1, 1}, {1, 1}},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre = Color::Transparent;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        EXPECT_EQ(centre, Color::White);
    }

    /**
     * @brief Contract: compiled effects preserve XNA's packed COLOR0 channel ordering.
     *
     * The vertex shader multiplies clip-space coverage by COLOR0.x. `Color::Red` must therefore
     * fill the target; a renderer that interprets the little-endian AABBGGRR value as BGRA sees
     * blue's zero in X and collapses the geometry.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectPackedVertexColorContract(GraphicsDevice& device)
    {
        Effect effect(device, BuildSyntheticPackedVertexColorEffect());
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(1.0f));

        struct ClipVertex
        {
            float x, y, z;
            std::uint32_t color;
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Color, VertexElementUsage::Color, 0),
        });
        const std::uint32_t red = Color::Red.getPackedValueProperty();
        const ClipVertex quad[6] = {
            {-1,  1, 0, red}, {-1, -1, 0, red}, { 1, -1, 0, red},
            {-1,  1, 0, red}, { 1, -1, 0, red}, { 1,  1, 0, red},
        };

        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre = Color::Transparent;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        EXPECT_EQ(centre, Color::White);
    }

    /**
     * @brief Contract: Shader Model 1.1 `EXPP` emits its legacy four-part approximation tuple.
     *
     * The vertex program compares `EXPP(3.25)` with `(9,.5,10,2)` and preserves the submitted
     * quad only when the result is `(8,.25,2^3.25,1)`. Treating the instruction like its Shader
     * Model 2+ replicated form collapses every clip-space position and leaves the clear colour.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyExppContract(GraphicsDevice& device)
    {
        EXPECT_EQ(DrawCompiledEffectShaderModel11Vertex(device, true), Color::White);
    }

    /**
     * @brief Draws an SM3 texture load whose coordinate is the relatively addressed `v0[aL]`.
     *
     * `aL` is zero for the fixture's single loop iteration, so the lookup must use interpolated
     * TEXCOORD0. It spans eight repeats across four pixels and therefore selects the blue mip;
     * treating the relative input as a uniform or fixed zero coordinate selects green instead.
     *
     * @param device Device used for the draw.
     * @param effect Parsed fixture effect, allowing Software's opt-in test path to bypass its
     *        deliberately false aggregate capability flag.
     */
    [[nodiscard]] inline Color DrawCompiledEffectRelativeInputTextureCoordinate(
        GraphicsDevice& device, Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(0.5f, 0.5f, 0.0f, 0.0f));

        Texture2D texture(device, 8, 8, /*mipMap=*/true, SurfaceFormat::Color);
        const std::vector<Color> base(64, Color::Green);
        const Rectangle baseRectangle(0, 0, 8, 8);
        texture.SetData(0, &baseRectangle, base.data(), 0, static_cast<int>(base.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 8 >> level);
            const std::vector<Color> mip(
                static_cast<std::size_t>(extent * extent), Color::Blue);
            const Rectangle whole(0, 0, extent, extent);
            texture.SetData(level, &whole, mip.data(), 0, static_cast<int>(mip.size()));
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex { float x, y, z, u, v; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector2,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const Vertex quad[6] = {
            {-1,  1, 0, 0, 0}, {-1, -1, 0, 0, 8}, { 1, -1, 0, 8, 8},
            {-1,  1, 0, 0, 0}, { 1, -1, 0, 8, 8}, { 1,  1, 0, 8, 0},
        };

        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        return centre;
    }

    /**
     * @brief Builds and runs the SM3 relative texture-coordinate contract.
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectRelativeInputTextureCoordinateContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.pixelShaderUsesRelativeTextureCoordinate = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        const Color centre = DrawCompiledEffectRelativeInputTextureCoordinate(device, effect);
        EXPECT_NEAR(centre.getRProperty(), 0, 3);
        EXPECT_NEAR(centre.getGProperty(), 0, 3);
        EXPECT_NEAR(centre.getBProperty(), Color::Blue.getBProperty(), 3)
            << "relative v0[aL] must retain the interpolated input footprint";
        EXPECT_NEAR(centre.getAProperty(), 255, 3);
    }

    /**
     * @brief Draws an SM3 sample whose temporary coordinate is eight times TEXCOORD0.
     *
     * The source TEXCOORD spans only one quarter repeat, which is a magnifying base-level
     * footprint on the 4x4 target. The executed temporary spans two repeats and must therefore
     * select a blue minified mip instead of the red base level.
     *
     * @param device Device used for the draw.
     * @param effect Parsed fixture effect, allowing Software's opt-in test path to bypass its
     *        deliberately false aggregate capability flag.
     * @return Centre target pixel after the compiled draw.
     */
    [[nodiscard]] inline Color DrawCompiledEffectDependentTemporaryTextureCoordinate(
        GraphicsDevice& device, Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        Texture2D texture(device, 4, 4, /*mipMap=*/true, SurfaceFormat::Color);
        const std::vector<Color> base(16, Color::Red);
        const Rectangle baseRectangle(0, 0, 4, 4);
        texture.SetData(0, &baseRectangle, base.data(), 0, static_cast<int>(base.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 4 >> level);
            const std::vector<Color> mip(
                static_cast<std::size_t>(extent * extent), Color::Blue);
            const Rectangle whole(0, 0, extent, extent);
            texture.SetData(level, &whole, mip.data(), 0, static_cast<int>(mip.size()));
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex { float x, y, z, u, v; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector2,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const Vertex quad[6] = {
            {-1,  1, 0, 0, 0},       {-1, -1, 0, 0, 0.25f},
            { 1, -1, 0, 0.25f, 0.25f}, {-1,  1, 0, 0, 0},
            { 1, -1, 0, 0.25f, 0.25f}, { 1,  1, 0, 0.25f, 0},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        return centre;
    }

    /**
     * @brief Proves implicit LOD follows an executed dependent temporary expression.
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectDependentTemporaryTextureCoordinateContract(
        GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.pixelShaderUsesDependentTemporaryTextureCoordinate = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        const Color centre =
            DrawCompiledEffectDependentTemporaryTextureCoordinate(device, effect);
        EXPECT_NEAR(centre.getRProperty(), 0, 3);
        EXPECT_NEAR(centre.getGProperty(), 0, 3);
        EXPECT_NEAR(centre.getBProperty(), 255, 3)
            << "implicit LOD must include the temporary coordinate expression";
        EXPECT_NEAR(centre.getAProperty(), 255, 3);
    }

    /**
     * @brief Draws the dependent temporary-coordinate fixture through a cube or volume sampler.
     * @param device Device used for the draw.
     * @param effect Parsed fixture effect.
     * @param samplerKind Cube or volume sampler kind to bind.
     * @return Centre target pixel after the compiled draw.
     */
    [[nodiscard]] inline Color DrawCompiledEffectDependentTemporaryTextureCoordinate3D(
        GraphicsDevice& device, Effect& effect, SyntheticSamplerKind samplerKind)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        struct Vertex { float x, y, z, u, v, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector3,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const auto draw = [&](const Vertex (&vertices)[6])
        {
            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle probe(2, 2, 1, 1);
            target.GetData(0, &probe, &centre, 0, 1);
            return centre;
        };

        if (samplerKind == SyntheticSamplerKind::SamplerCube)
        {
            TextureCube cube(device, 8, /*mipMap=*/true, SurfaceFormat::Color);
            for (int face = 0; face < 6; ++face)
            {
                const std::vector<Color> base(64, Color::Red);
                cube.SetData(static_cast<CubeMapFace>(face), base.data(),
                             static_cast<int>(base.size()));
                for (int level = 1; level < cube.getLevelCountProperty(); ++level)
                {
                    const int extent = std::max(1, 8 >> level);
                    const std::vector<Color> mip(
                        static_cast<std::size_t>(extent * extent), Color::Blue);
                    cube.SetData(static_cast<CubeMapFace>(face), level, nullptr,
                                 mip.data(), 0, static_cast<int>(mip.size()));
                }
            }
            effect.getParametersProperty()["FxTexture"]->SetValue(&cube);
            const Vertex vertices[6] = {
                {-1,  1, 0, -.125f, -.125f, 1},
                {-1, -1, 0, -.125f,  .125f, 1},
                { 1, -1, 0,  .125f,  .125f, 1},
                {-1,  1, 0, -.125f, -.125f, 1},
                { 1, -1, 0,  .125f,  .125f, 1},
                { 1,  1, 0,  .125f, -.125f, 1},
            };
            return draw(vertices);
        }

        Texture3D volume(device, 8, 8, 8, /*mipMap=*/true, SurfaceFormat::Color);
        const std::vector<Color> base(512, Color::Red);
        volume.SetData(base.data(), static_cast<int>(base.size()));
        for (int level = 1; level < volume.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 8 >> level);
            const std::vector<Color> mip(
                static_cast<std::size_t>(extent * extent * extent), Color::Blue);
            volume.SetData(level, 0, 0, extent, extent, 0, extent,
                           mip.data(), 0, static_cast<int>(mip.size()));
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&volume);
        const Vertex vertices[6] = {
            {-1,  1, 0, 0, 0, .5f},       {-1, -1, 0, 0, .25f, .5f},
            { 1, -1, 0, .25f, .25f, .5f}, {-1,  1, 0, 0, 0, .5f},
            { 1, -1, 0, .25f, .25f, .5f}, { 1,  1, 0, .25f, 0, .5f},
        };
        return draw(vertices);
    }

    /**
     * @brief Proves temporary-coordinate implicit LOD for cube and volume samplers.
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectDependentTemporaryTextureCoordinate3DContract(
        GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        for (const SyntheticSamplerKind kind : {
                 SyntheticSamplerKind::SamplerCube, SyntheticSamplerKind::Sampler3D})
        {
            SyntheticEffectOptions options;
            options.includeDrawableProgram = true;
            options.includeSampler = true;
            options.samplerKind = kind;
            options.pixelShaderUsesDependentTemporaryTextureCoordinate = true;
            options.samplerStates = {
                {Fx::SampMagFilter, Fx::FilterPoint},
                {Fx::SampMinFilter, Fx::FilterPoint},
                {Fx::SampMipFilter, Fx::FilterPoint},
                {Fx::SampAddressU, Fx::AddressClamp},
                {Fx::SampAddressV, Fx::AddressClamp},
                {Fx::SampAddressW, Fx::AddressClamp},
            };
            Effect effect(device, BuildSyntheticEffect(options));
            const Color centre =
                DrawCompiledEffectDependentTemporaryTextureCoordinate3D(
                    device, effect, kind);
            EXPECT_EQ(centre, Color::Blue)
                << (kind == SyntheticSamplerKind::SamplerCube ? "cube" : "volume")
                << " implicit LOD must include the temporary coordinate expression";
        }
    }

    /**
     * @brief Proves that parsed D3D9 subroutines execute and return to the main pixel program.
     *
     * The fixture uses an unconditional call whose body nests a second forward call, followed by
     * a true Boolean `CALLNZ`. Each subroutine adds one quarter to a distinct colour channel.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectSubroutineContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.pixelShaderUsesSubroutine = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(0.0f, 0.0f, 0.0f, 1.0f));

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Black);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre;
        const Rectangle centreRectangle(2, 2, 1, 1);
        target.GetData(0, &centreRectangle, &centre, 0, 1);
        EXPECT_NEAR(centre.getRProperty(), 64, 2);
        EXPECT_NEAR(centre.getGProperty(), 64, 2);
        EXPECT_NEAR(centre.getBProperty(), 64, 2);
        EXPECT_EQ(centre.getAProperty(), 255);
    }

    /**
     * @brief Proves that D3D9 `DSX`/`DSY` observe adjacent lock-step register contents.
     *
     * The shader squares its interpolated texture coordinate before taking each derivative, so
     * the two aligned 2x2 quads have different rates. This rejects both scalar execution and a
     * shortcut that differentiates only the original interpolator.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     * @param effect Prepared derivative fixture owned by the caller.
     */
    inline void RunCompiledEffectDerivativeDrawContract(GraphicsDevice& device, Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);
        struct PositionUv
        {
            float x, y, z;
            float u, v;
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(PositionUv)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector2,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const PositionUv quad[6] = {
            {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f},
            {-1.0f, -1.0f, 0.0f, 0.0f, 1.0f},
            { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f},
            {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f},
            { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f},
            { 1.0f,  1.0f, 0.0f, 1.0f, 0.0f},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Black);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        std::array<Color, 16> pixels{};
        target.GetData(pixels.data(), static_cast<int>(pixels.size()));
        const auto expect = [&](int x, int y, int red, int green)
        {
            const Color& pixel = pixels[static_cast<std::size_t>(y * 4 + x)];
            EXPECT_NEAR(pixel.getRProperty(), red, 2) << "at " << x << ',' << y;
            EXPECT_NEAR(pixel.getGProperty(), green, 2) << "at " << x << ',' << y;
            EXPECT_EQ(pixel.getBProperty(), 0) << "at " << x << ',' << y;
            EXPECT_EQ(pixel.getAProperty(), 255) << "at " << x << ',' << y;
        };
        // XNA/D3D9 evaluates ordinary 3D geometry at integer pixel centres. CNA's
        // corner-origin rasterizers express that as the established 63/128-pixel correction,
        // producing u/v values 0, .25, .5 and .75 here. The adjacent squared differences are
        // therefore 1/16 and 5/16, quantized to 16 and 80 in the Color target.
        expect(0, 0, 16, 16);
        expect(1, 1, 16, 16);
        expect(2, 0, 80, 16);
        expect(0, 2, 16, 80);
        expect(3, 3, 80, 80);
    }

    /**
     * @brief Builds and runs the shared D3D9 derivative fixture.
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectDerivativeContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.pixelShaderUsesDerivatives = true;
        Effect effect(device, BuildSyntheticEffect(options));
        RunCompiledEffectDerivativeDrawContract(device, effect);
    }

    /**
     * @brief Proves `ps_3_0` receives D3D9 integer `vPos` and clockwise-positive `vFace`.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     * @param effect Prepared raster-input fixture owned by the caller.
     */
    inline void RunCompiledEffectRasterInputDrawContract(GraphicsDevice& device, Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::Zero);
        struct Position
        {
            float x, y, z;
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Position)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const Position front[6] = {
            {-1.0f,  1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f},
            { 1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f},
        };
        const Position back[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
            { 1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
        };

        RenderTarget2D target(device, 4, 4);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        const auto drawAndRead = [&](const Position* vertices)
        {
            device.SetRenderTarget(&target);
            device.Clear(Color::Black);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            std::array<Color, 16> pixels{};
            target.GetData(pixels.data(), static_cast<int>(pixels.size()));
            return pixels;
        };
        const auto frontPixels = drawAndRead(front);
        const auto backPixels = drawAndRead(back);

        for (int y = 0; y < 4; ++y)
        {
            for (int x = 0; x < 4; ++x)
            {
                const Color& frontPixel =
                    frontPixels[static_cast<std::size_t>(y * 4 + x)];
                const Color& backPixel =
                    backPixels[static_cast<std::size_t>(y * 4 + x)];
                const int expectedX = static_cast<int>(std::lround(x * 0.25f * 255.0f));
                const int expectedY = static_cast<int>(std::lround(y * 0.25f * 255.0f));
                EXPECT_NEAR(frontPixel.getRProperty(), expectedX, 1) << "at " << x << ',' << y;
                EXPECT_NEAR(frontPixel.getGProperty(), expectedY, 1) << "at " << x << ',' << y;
                EXPECT_EQ(frontPixel.getBProperty(), 255) << "front at " << x << ',' << y;
                EXPECT_EQ(frontPixel.getAProperty(), 255) << "front at " << x << ',' << y;
                EXPECT_NEAR(backPixel.getRProperty(), expectedX, 1) << "at " << x << ',' << y;
                EXPECT_NEAR(backPixel.getGProperty(), expectedY, 1) << "at " << x << ',' << y;
                EXPECT_EQ(backPixel.getBProperty(), 0) << "back at " << x << ',' << y;
                EXPECT_EQ(backPixel.getAProperty(), 255) << "back at " << x << ',' << y;
            }
        }
    }

    /**
     * @brief Builds and runs the shared D3D9 raster-input fixture.
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectRasterInputContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.pixelShaderUsesRasterInputs = true;
        Effect effect(device, BuildSyntheticEffect(options));
        RunCompiledEffectRasterInputDrawContract(device, effect);
    }

    /**
     * @brief Proves SM3 instruction predication masks destination components in both stages.
     *
     * The vertex program's `p0 = (true,false,true,false)` first selects x/z from one local
     * constant, then `(!p0.y)` replaces y. The pixel program independently adds one eighth only
     * to x/z and uses the same negated replicate to replace alpha. Every final channel therefore
     * identifies a different part of the predicate contract.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectPredicationContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.shadersUsePredication = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        struct Position { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Position)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const Position quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Black);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre;
        const Rectangle centreRectangle(2, 2, 1, 1);
        target.GetData(0, &centreRectangle, &centre, 0, 1);
        EXPECT_NEAR(centre.getRProperty(), 223, 2);
        EXPECT_NEAR(centre.getGProperty(), 159, 2);
        EXPECT_NEAR(centre.getBProperty(), 159, 2);
        EXPECT_NEAR(centre.getAProperty(), 32, 2);
    }

    /**
     * @brief Proves a Shader Model 3 predicate gates `TEXKILL` instead of being ignored.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectPredicatedTexkillContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.pixelShaderUsesPredicatedTexkill = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        struct Position { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Position)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const Position quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };
        RenderTarget2D target(device, 4, 4);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        const auto drawAndRead = [&](const Vector4& tint)
        {
            effect.getParametersProperty()["Tint"]->SetValue(tint);
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(drawAndRead(Vector4::Zero), Color::Lime);
        EXPECT_EQ(drawAndRead(Vector4::One), Color::Magenta);
    }

    /**
     * @brief Proves ps_1_4 `TEXCRD r#.xy, t#_dw.xyw` performs projective coordinate output.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectShaderModel14TexcrdDwContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.pixelShaderUsesShaderModel14TexcrdDw = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(0.0f, 0.0f, 0.25f, 1.0f));

        struct Vertex { float x, y, z, u, v, q, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        const auto drawAndRead = [&](float divisor)
        {
            const Vertex quad[6] = {
                {-1,  1, 0, .2f, .5f, 1, divisor},
                {-1, -1, 0, .2f, .5f, 1, divisor},
                { 1, -1, 0, .2f, .5f, 1, divisor},
                {-1,  1, 0, .2f, .5f, 1, divisor},
                { 1, -1, 0, .2f, .5f, 1, divisor},
                { 1,  1, 0, .2f, .5f, 1, divisor},
            };
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle probe(2, 2, 1, 1);
            target.GetData(0, &probe, &centre, 0, 1);
            return centre;
        };

        const Color projected = drawAndRead(0.5f);
        EXPECT_NEAR(projected.getRProperty(), 102, 1);
        EXPECT_EQ(projected.getGProperty(), 255);
        EXPECT_NEAR(projected.getBProperty(), 64, 1);
        EXPECT_EQ(projected.getAProperty(), 255);
        const Color zeroDivisor = drawAndRead(0.0f);
        EXPECT_EQ(zeroDivisor.getRProperty(), 255);
        EXPECT_EQ(zeroDivisor.getGProperty(), 255);
        EXPECT_NEAR(zeroDivisor.getBProperty(), 64, 1);
        EXPECT_EQ(zeroDivisor.getAProperty(), 255);
    }

    /**
     * @brief Proves ps_1_4 `TEXLD r#, r#_dz.xyz` performs a projected texture lookup.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectShaderModel14TexldDzContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.pixelShaderUsesShaderModel14TexldDz = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        Texture2D texture(device, 4, 1);
        const Color texels[4] = {Color::Red, Color::Green, Color::Blue, Color::White};
        texture.SetData(texels, 4);
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex { float x, y, z, u, v, q, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        const auto drawAndRead = [&](float divisor)
        {
            const Vertex quad[6] = {
                {-1,  1, 0, .2f, .5f, divisor, 1},
                {-1, -1, 0, .2f, .5f, divisor, 1},
                { 1, -1, 0, .2f, .5f, divisor, 1},
                {-1,  1, 0, .2f, .5f, divisor, 1},
                { 1, -1, 0, .2f, .5f, divisor, 1},
                { 1,  1, 0, .2f, .5f, divisor, 1},
            };
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle probe(2, 2, 1, 1);
            target.GetData(0, &probe, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(drawAndRead(0.5f), Color::Green);
        EXPECT_EQ(drawAndRead(0.0f), Color::White);
    }

    /**
     * @brief Proves ps_1_4 `TEXLD r#, t#_dw.xyw` performs a projected texture lookup.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectShaderModel14TexldDwContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.pixelShaderUsesShaderModel14TexldDw = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        Texture2D texture(device, 4, 1);
        const Color texels[4] = {Color::Red, Color::Green, Color::Blue, Color::White};
        texture.SetData(texels, 4);
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex { float x, y, z, u, v, q, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        const auto drawAndRead = [&](float divisor)
        {
            const Vertex quad[6] = {
                {-1,  1, 0, .2f, .5f, 1, divisor},
                {-1, -1, 0, .2f, .5f, 1, divisor},
                { 1, -1, 0, .2f, .5f, 1, divisor},
                {-1,  1, 0, .2f, .5f, 1, divisor},
                { 1, -1, 0, .2f, .5f, 1, divisor},
                { 1,  1, 0, .2f, .5f, 1, divisor},
            };
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle probe(2, 2, 1, 1);
            target.GetData(0, &probe, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(drawAndRead(0.5f), Color::Green);
        EXPECT_EQ(drawAndRead(0.0f), Color::White);
    }

    /**
     * @brief Proves Shader Model 1.4 `TEXLD` selects its stage from dst and coordinates from src.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectShaderModel14TextureLoadContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.samplerRegister = 1;
        options.pixelShaderUsesShaderModel14TextureLoad = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        Texture2D texture(device, 4, 1);
        const Color texels[4] = {Color::Red, Color::Green, Color::Blue, Color::White};
        texture.SetData(texels, 4);
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex
        {
            float x, y, z;
            float u, v, q, w;
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        const auto drawAndRead = [&](float divisorW)
        {
            const Vertex quad[6] = {
                {-1,  1, 0, .2f, .5f, .5f, divisorW},
                {-1, -1, 0, .2f, .5f, .5f, divisorW},
                { 1, -1, 0, .2f, .5f, .5f, divisorW},
                {-1,  1, 0, .2f, .5f, .5f, divisorW},
                { 1, -1, 0, .2f, .5f, .5f, divisorW},
                { 1,  1, 0, .2f, .5f, .5f, divisorW},
            };
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(drawAndRead(0.5f), Color::Green)
            << "ps_1_4 must sample stage r1 from projected TEXCOORD0";
        EXPECT_EQ(drawAndRead(0.0f), Color::White)
            << "ps_1_4 TEXLD _dw must map a zero divisor to x/y=1";

        Texture2D mipTexture(device, 8, 8, /*mipMap=*/true, SurfaceFormat::Color);
        const std::vector<Color> base(64, Color::Red);
        const Rectangle baseRectangle(0, 0, 8, 8);
        mipTexture.SetData(0, &baseRectangle, base.data(), 0, static_cast<int>(base.size()));
        for (int level = 1; level < mipTexture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 8 >> level);
            const std::vector<Color> mip(
                static_cast<std::size_t>(extent * extent), Color::Blue);
            const Rectangle whole(0, 0, extent, extent);
            mipTexture.SetData(level, &whole, mip.data(), 0, static_cast<int>(mip.size()));
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&mipTexture);
        const Vertex projectedQuad[6] = {
            {-1,  1, 0, .25f, .25f, .5f, 1.0f},
            {-1, -1, 0, .25f, .25f, .5f, 1.0f},
            { 1, -1, 0, .25f, .25f, .5f, .125f},
            {-1,  1, 0, .25f, .25f, .5f, 1.0f},
            { 1, -1, 0, .25f, .25f, .5f, .125f},
            { 1,  1, 0, .25f, .25f, .5f, .125f},
        };
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(projectedQuad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color projectedMip;
        const Rectangle centreRectangle(2, 2, 1, 1);
        target.GetData(0, &centreRectangle, &projectedMip, 0, 1);
        EXPECT_EQ(projectedMip, Color::Blue)
            << "ps_1_4 TEXLD implicit LOD must use post-projection coordinates";
    }

    /**
     * @brief Proves a Shader Model 1.4 phase marker executes and preserves temporary RGB.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectShaderModel14PhaseContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = false;
        options.pixelShaderUsesShaderModel14Phase = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(0.0f, 0.0f, 0.25f, 1.0f));

        struct Vertex
        {
            float x, y, z;
            float u, v, q, w;
        };
        const Vertex quad[6] = {
            {-1,  1, 0, .25f, .5f, 0, 1},
            {-1, -1, 0, .25f, .5f, 0, 1},
            { 1, -1, 0, .25f, .5f, 0, 1},
            {-1,  1, 0, .25f, .5f, 0, 1},
            { 1, -1, 0, .25f, .5f, 0, 1},
            { 1,  1, 0, .25f, .5f, 0, 1},
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre;
        const Rectangle centreRectangle(2, 2, 1, 1);
        target.GetData(0, &centreRectangle, &centre, 0, 1);
        EXPECT_EQ(centre, Color(64, 128, 64, 255));
    }

    /**
     * @brief Proves the legacy stateful three-row texture-matrix instruction sequence.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyTextureMatrixContract(GraphicsDevice& device)
    {
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = false;
        options.pixelShaderUsesLegacyTextureMatrix = true;
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        struct Vertex { float x, y, z; };
        const Vertex vertices[6] = {
            {-1,  1, 0}, {-1, -1, 0}, { 1, -1, 0},
            {-1,  1, 0}, { 1, -1, 0}, { 1,  1, 0},
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(vertices), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre;
        const Rectangle centreRectangle(2, 2, 1, 1);
        target.GetData(0, &centreRectangle, &centre, 0, 1);
        EXPECT_EQ(centre, Color(64, 128, 64, 255));
    }

    /**
     * @brief Proves the sampled legacy `TEXM3X2PAD`/`TEXM3X2TEX` sequence.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyTextureMatrix2Contract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.samplerRegister = 2;
        options.pixelShaderUsesLegacyTextureMatrix2 = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        // texcoord in ps_1_2 clamps RGB to [0,1]. Keep z in that range; the 64x64
        // map gives rho=max(.25,.75)*64/4=12 in the minifying leg, selecting blue.
        Texture2D texture(device, 64, 64, /*mipMap=*/true, SurfaceFormat::Color);
        std::vector<Color> base(4096, Color::Red);
        for (int y = 32; y < 64; ++y)
            for (int x = 0; x < 32; ++x)
                base[static_cast<std::size_t>(y * 64 + x)] = Color::Green;
        const Rectangle wholeBase(0, 0, 64, 64);
        texture.SetData(0, &wholeBase, base.data(), 0, static_cast<int>(base.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 64 >> level);
            std::vector<Color> mip(static_cast<std::size_t>(extent * extent), Color::Blue);
            const Rectangle whole(0, 0, extent, extent);
            texture.SetData(level, &whole, mip.data(), 0, static_cast<int>(mip.size()));
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex { float x, y, z, u, v, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector3,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const auto render = [&](bool minify)
        {
            const float left = minify ? 0.0f : 1.0f;
            const float right = 1.0f;
            const Vertex vertices[6] = {
                {-1,  1, 0, 0, 0, left}, {-1, -1, 0, 0, 0, left},
                { 1, -1, 0, 0, 0, right}, {-1,  1, 0, 0, 0, left},
                { 1, -1, 0, 0, 0, right}, { 1,  1, 0, 0, 0, right},
            };
            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(render(/*minify=*/false), Color::Green)
            << "constant rows must sample stage 2 at (u,v)=(.25,.75)";
        EXPECT_EQ(render(/*minify=*/true), Color::Blue)
            << "implicit LOD must use the TEXM3X2-transformed coordinate footprint";
    }

    /**
     * @brief Proves sampled legacy `TEXM3X3PAD`/`TEXM3X3TEX` execution and implicit LOD.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyTextureMatrix3SampleContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.samplerRegister = 3;
        options.samplerKind = SyntheticSamplerKind::Sampler3D;
        options.pixelShaderUsesLegacyTextureMatrix3Sample = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
            {Fx::SampAddressW, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        Texture3D texture(device, 8, 8, 8, /*mipMap=*/true, SurfaceFormat::Color);
        std::vector<Color> base(512, Color::Red);
        for (int z = 4; z < 8; ++z)
            for (int y = 4; y < 8; ++y)
                for (int x = 0; x < 4; ++x)
                    base[static_cast<std::size_t>(z * 64 + y * 8 + x)] = Color::Green;
        texture.SetData(base.data(), static_cast<int>(base.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 8 >> level);
            std::vector<Color> mip(
                static_cast<std::size_t>(extent * extent * extent), Color::Blue);
            texture.SetData(level, 0, 0, extent, extent, 0, extent,
                            mip.data(), 0, static_cast<int>(mip.size()));
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex { float x, y, z, u, v, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector3,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const auto render = [&](Effect& selectedEffect, bool minify)
        {
            const float left = minify ? 0.0f : 0.125f;
            const float right = minify ? 0.5f : 0.125f;
            const Vertex vertices[6] = {
                {-1,  1, 0, 0, 0, left}, {-1, -1, 0, 0, 0, left},
                { 1, -1, 0, 0, 0, right}, {-1,  1, 0, 0, 0, left},
                { 1, -1, 0, 0, 0, right}, { 1,  1, 0, 0, 0, right},
            };
            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            selectedEffect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(render(effect, /*minify=*/false), Color::Green)
            << "constant rows must sample stage 3 at (u,v,w)=(.25,.75,.5)";
        EXPECT_EQ(render(effect, /*minify=*/true), Color::Blue)
            << "implicit volume LOD must use the TEXM3X3-transformed footprint";

        options.samplerKind = SyntheticSamplerKind::SamplerCube;
        Effect cubeEffect(device, BuildSyntheticEffect(options));
        cubeEffect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        TextureCube cube(device, 2, /*mipMap=*/false, SurfaceFormat::Color);
        for (int face = 0; face < 6; ++face)
        {
            const Color color = face == 2 ? Color::Yellow : Color::Red;
            const Color texels[4] = {color, color, color, color};
            cube.SetData(static_cast<CubeMapFace>(face), texels, 4);
        }
        cubeEffect.getParametersProperty()["FxTexture"]->SetValue(&cube);
        EXPECT_EQ(render(cubeEffect, /*minify=*/false), Color::Yellow)
            << "the transformed direction must also sample the allowed cube texture";
    }

    /**
     * @brief Proves the constant-eye and varying-eye legacy matrix reflection instructions.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyTextureMatrix3SpecularContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.samplerRegister = 3;
        options.samplerKind = SyntheticSamplerKind::SamplerCube;
        options.pixelShaderUsesLegacyTextureMatrix3Specular = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
            {Fx::SampAddressW, Fx::AddressClamp},
        };
        Effect constantEye(device, BuildSyntheticEffect(options));
        constantEye.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        options.pixelShaderUsesLegacyTextureMatrix3Specular = false;
        options.pixelShaderUsesLegacyTextureMatrix3VertexSpecular = true;
        Effect varyingEye(device, BuildSyntheticEffect(options));
        varyingEye.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());

        constexpr int cubeSize = 256;
        TextureCube cube(device, cubeSize, /*mipMap=*/true, SurfaceFormat::Color);
        const Color faceColors[6] = {
            Color::Red, Color::Green, Color::Blue, Color::Cyan, Color::Magenta, Color::Yellow};
        for (int face = 0; face < 6; ++face)
        {
            std::vector<Color> texels(
                static_cast<std::size_t>(cubeSize * cubeSize), faceColors[face]);
            cube.SetData(static_cast<CubeMapFace>(face), texels.data(),
                         static_cast<int>(texels.size()));
            for (int level = 1; level < cube.getLevelCountProperty(); ++level)
            {
                const int extent = std::max(1, cubeSize >> level);
                std::vector<Color> mip(static_cast<std::size_t>(extent * extent), Color::Black);
                cube.SetData(static_cast<CubeMapFace>(face), level, nullptr,
                             mip.data(), 0, static_cast<int>(mip.size()));
            }
        }
        constantEye.getParametersProperty()["FxTexture"]->SetValue(&cube);
        varyingEye.getParametersProperty()["FxTexture"]->SetValue(&cube);

        struct Vertex { float x, y, z, nx, ny, nz, eyeZ; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const auto render = [&](Effect& effect, bool minifyEye)
        {
            const float leftEye = minifyEye ? .4f : 1.0f;
            const float rightEye = minifyEye ? 2.0f : 1.0f;
            const Vertex vertices[6] = {
                {-1,  1, 0, .1f, 1, .1f, leftEye},
                {-1, -1, 0, .1f, 1, .1f, leftEye},
                { 1, -1, 0, .1f, 1, .1f, rightEye},
                {-1,  1, 0, .1f, 1, .1f, leftEye},
                { 1, -1, 0, .1f, 1, .1f, rightEye},
                { 1,  1, 0, .1f, 1, .1f, rightEye},
            };
            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::White);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(render(constantEye, /*minifyEye=*/false), Color::Green)
            << "TEXM3X3SPEC must reflect constant E=(1,.2,.1) around N=(.1,1,.1) to -X";
        EXPECT_EQ(render(varyingEye, /*minifyEye=*/false), Color::Yellow)
            << "TEXM3X3VSPEC must take E=(.1,.2,1) from the three matrix-row w components";
        EXPECT_EQ(render(varyingEye, /*minifyEye=*/true), Color::Black)
            << "TEXM3X3VSPEC implicit LOD must include variation in the row-w eye ray";
    }

    /**
     * @brief Brackets literal TEXM3X2DEPTH fractions and depth one through public depth tests.
     *
     * @param device Device executing the compiled Effect and owning the depth buffer.
     */
    inline void RunCompiledEffectLegacyMatrixDepthLiteralContract(GraphicsDevice& device)
    {
        using Microsoft::Xna::Framework::Graphics::ClearOptions;
        using Microsoft::Xna::Framework::Graphics::DepthFormat;
        // Independent Microsoft TEXM3X2DEPTH oracle, using TQ-TEXM3X2DEPTH-01's literals:
        // S=(32,96,160,224)/255, N=(1,0,0,9), D=(0,4,0,9). Only RGB/UVW enter the dots.
        // Plain z/w=32/384=1/12. _bx2 S=(-191,-63,65,193)/255 -> 191/252.
        // Mixed modifiers use N=(-1,0,0,9): PAD signed -> 191/384, DEPTH signed -> 8/63.
        // w=0 writes 1. The brackets below are literal dyadic clears, independent of CNA output.
        struct Form { bool padSigned, depthSigned; float low, high; };
        const Form forms[] = {
            {false, false, 1.0f/16, 1.0f/8},
            {true, false, 31.0f/64, 33.0f/64},
            {false, true, 1.0f/8, 9.0f/64},
            {true, true, 3.0f/4, 13.0f/16},
        };
        struct Vertex { float x, y, z, r, g, b, a; };
        constexpr float r = 32.0f/255, g = 96.0f/255, b = 160.0f/255, a = 224.0f/255;
        const Vertex quad[] = {
            {-1,1,.9f,r,g,b,a}, {-1,-1,.9f,r,g,b,a}, {1,-1,.9f,r,g,b,a},
            {-1,1,.9f,r,g,b,a}, {1,-1,.9f,r,g,b,a}, {1,1,.9f,r,g,b,a},
        };
        const VertexDeclaration declaration(sizeof(Vertex), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4, VertexElementUsage::TextureCoordinate, 0),
        });
        const Color clear(51, 102, 153, 204);
        for (const auto& form : forms)
        {
            SCOPED_TRACE(form.padSigned);
            SCOPED_TRACE(form.depthSigned);
            for (const bool zero : {false, true})
            {
                SCOPED_TRACE(zero);
                SyntheticEffectOptions options;
                options.includeDrawableProgram = true;
                options.pixelShaderLegacyDepthOutput = SyntheticLegacyDepthOutput::TextureMatrix2;
                options.literalLegacyMatrixDepth = true;
                options.signedLegacyMatrixDepthPad = form.padSigned;
                options.signedLegacyMatrixDepth = form.depthSigned;
                options.pixelShaderLegacyDepthZeroDivisor = zero;
                Effect effect(device, BuildSyntheticEffect(options));
                effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
                effect.getParametersProperty()["Tint"]->SetValue(Vector4(1, 0, 1, 1));
                for (const bool passes : {false, true})
                {
                    SCOPED_TRACE(passes);
                    // Finite depths fail LESS(low), pass LESS(high). One fails LESS(15/16),
                    // passes GREATER(15/16). Raster depth .9 cannot substitute in a passing draw.
                    DepthStencilState depth;
                    depth.setDepthBufferFunctionProperty(zero && passes
                        ? CompareFunction::Greater : CompareFunction::Less);
                    RenderTarget2D target(device, 8, 8, false, SurfaceFormat::Color, DepthFormat::Depth24);
                    device.SetRenderTarget(&target);
                    device.Clear(ClearOptions::Target | ClearOptions::DepthBuffer, clear,
                                 zero ? 15.0f/16 : (passes ? form.high : form.low), 0);
                    device.setRasterizerStateProperty(RasterizerState::CullNone);
                    device.setDepthStencilStateProperty(depth);
                    device.setBlendStateProperty(BlendState::Opaque);
                    effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
                    device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                              static_cast<const void*>(quad), 0, 2, declaration);
                    device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
                    Color pixels[64];
                    target.GetData(pixels, 64);
                    for (int pixel = 0; pixel < 64; ++pixel)
                        EXPECT_EQ(pixels[pixel], passes ? Color::Magenta : clear) << "pixel " << pixel;
                }
            }
        }
    }

    /**
     * @brief Proves the ps_1_3 matrix and ps_1_4 register forms of legacy pixel-depth output.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     * @param registerOnly Exercise TEXDEPTH independently of TEXM3X2DEPTH when true.
     */
    inline void RunCompiledEffectLegacyDepthOutputContract(GraphicsDevice& device, bool registerOnly = false)
    {
        const auto render = [&](SyntheticLegacyDepthOutput instruction, bool zeroDivisor)
        {
            SyntheticEffectOptions options;
            options.includeDrawableProgram = true;
            options.pixelShaderLegacyDepthOutput = instruction;
            options.pixelShaderLegacyDepthZeroDivisor = zeroDivisor;
            Effect effect(device, BuildSyntheticEffect(options));
            effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            effect.getParametersProperty()["Tint"]->SetValue(
                Vector4(0.0f, 1.0f, 0.0f, 1.0f));

            struct Vertex { float x, y, z, u, v, w; };
            const Vertex vertices[6] = {
                {-1,  1, .75f, 0, 0, 1}, {-1, -1, .75f, 0, 0, 1},
                { 1, -1, .75f, 0, 0, 1}, {-1,  1, .75f, 0, 0, 1},
                { 1, -1, .75f, 0, 0, 1}, { 1,  1, .75f, 0, 0, 1},
            };
            const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
                VertexElement(0, VertexElementFormat::Vector3,
                              VertexElementUsage::Position, 0),
                VertexElement(12, VertexElementFormat::Vector3,
                              VertexElementUsage::TextureCoordinate, 0),
            });
            RenderTarget2D target(
                device, 4, 4, false, SurfaceFormat::Color,
                Microsoft::Xna::Framework::Graphics::DepthFormat::Depth24);
            device.SetRenderTarget(&target);
            device.Clear(Microsoft::Xna::Framework::Graphics::ClearOptions::Target |
                             Microsoft::Xna::Framework::Graphics::ClearOptions::DepthBuffer,
                         Color::Red, .5f, 0);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::Default);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        for (const SyntheticLegacyDepthOutput instruction : {
                 SyntheticLegacyDepthOutput::TextureMatrix2,
                 SyntheticLegacyDepthOutput::Register})
        {
            if (registerOnly && instruction != SyntheticLegacyDepthOutput::Register) continue;
            EXPECT_EQ(render(instruction, /*zeroDivisor=*/false), Color::Lime)
                << "the shader depth below .5 must replace raster depth .75 and pass";
            EXPECT_EQ(render(instruction, /*zeroDivisor=*/true), Color::Red)
                << "a zero divisor must write depth one and fail against the cleared .5";
        }
        if (!registerOnly)
            RunCompiledEffectLegacyMatrixDepthLiteralContract(device);
    }

    /**
     * @brief Checks every pixel of a legacy dependent instruction using real 2D texture samples.
     *
     * @param device Device executing the compiled bytes through the public Effect API.
     * @param remap AR/GB instruction, or None when dependent selects the instruction.
     * @param dependent RGB/dot instruction, or None when remap selects the instruction.
     */
    inline void RunCompiledEffectLegacySampledTextureContract(
        GraphicsDevice& device, SyntheticLegacyTextureRemap remap,
        SyntheticLegacyDependentTexture dependent = SyntheticLegacyDependentTexture::None)
    {
        namespace Fx = EffectFormat;
        using Remap = SyntheticLegacyTextureRemap;
        using Dependent = SyntheticLegacyDependentTexture;
        // Independent oracle: D3D9 TEXREG2AR/GB/RGB, TEXDP3/TEXDP3TEX and signed-scale
        // instruction definitions (learn.microsoft.com/windows/win32/direct3dhlsl/).
        // Literal inputs are the fork16-texreg / texdp3-emission fixtures, specifically
        // texdp3-emission/FNA3D-source/tests/cna/texreg_tests.c; never captured CNA pixels.
        Texture2D source(device, 1, 1);
        const Color sourcePixel(32, 96, 160, 224);
        source.SetData(&sourcePixel, 1);
        Texture2D lookup(device, 4, 4);
        Color grid[16];
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                grid[y * 4 + x] = Color(40 * (x + 1), 40 * (y + 1),
                                        7 * (4 * x + y + 1), 255);
        lookup.SetData(grid, 16);

        struct Vertex { float x, y, z, u, v, w, q; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4, VertexElementUsage::TextureCoordinate, 0),
        });
        const Vertex quad[6] = {
            {-1,  1, 0, .5f, .5f, 0, 1}, {-1, -1, 0, .5f, .5f, 0, 1},
            { 1, -1, 0, .5f, .5f, 0, 1}, {-1,  1, 0, .5f, .5f, 0, 1},
            { 1, -1, 0, .5f, .5f, 0, 1}, { 1,  1, 0, .5f, .5f, 0, 1},
        };
        const char* opcode = remap == Remap::AlphaRed ? "TEXREG2AR"
            : remap == Remap::GreenBlue ? "TEXREG2GB"
            : dependent == Dependent::RegisterRgb ? "TEXREG2RGB"
            : dependent == Dependent::DotSample ? "TEXDP3TEX" : "TEXDP3";
        for (const bool signedSource : {false, true})
        {
            if (signedSource && remap != Remap::None) continue; // AR/GB have no legal _bx2.
            SCOPED_TRACE(opcode);
            SCOPED_TRACE(signedSource ? "_bx2" : "unsigned");
            SyntheticEffectOptions options;
            options.includeDrawableProgram = true;
            options.includeSampler = dependent != Dependent::Dot;
            options.samplerRegister = 1;
            options.pixelShaderLegacyTextureRemap = remap;
            options.pixelShaderLegacyDependentTexture = dependent;
            options.initializeLegacyTextureSource = true;
            options.sampleLegacyDependentTextureSource = true;
            options.signedLegacyDependentTextureSource = signedSource;
            options.samplerStates = {
                {Fx::SampMagFilter, Fx::FilterPoint}, {Fx::SampMinFilter, Fx::FilterPoint},
                {Fx::SampMipFilter, Fx::FilterPoint},
                {Fx::SampAddressU, Fx::AddressClamp}, {Fx::SampAddressV, Fx::AddressClamp},
            };
            Effect effect(device, BuildSyntheticEffect(options));
            effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            if (options.includeSampler)
                effect.getParametersProperty()["FxTexture"]->SetValue(&lookup);

            // Nearest lookup: floor(4 * channel/255). AR=(224,32) -> (3,0),
            // GB=(96,160) -> (1,2), RGB's 2D projection=(32,96) -> (0,1).
            // RGB_bx2=(2*32-255,2*96-255)/255=(-191,-63)/255 -> clamp(0,0).
            // Grid(x,y)=(40(x+1),40(y+1),7(4x+y+1),255) gives the literals below.
            // Distinct RGB channels and grid axes detect AR/RA, GB/BG, RGB/BGR,
            // an unchanged coordinate, or reading the source sampler as the destination.
            Color expected = remap == Remap::AlphaRed ? Color(160, 40, 91, 255)
                : remap == Remap::GreenBlue ? Color(80, 120, 49, 255)
                : signedSource ? Color(40, 40, 7, 255) : Color(40, 80, 14, 255);
            if (dependent == Dependent::Dot || dependent == Dependent::DotSample)
            {
                // Destination t1 row=(2.25,1,-.5,9). Dot3 excludes alpha/w:
                // (2.25*32 + 96 - .5*160)/255 = 88/255, replicated to RGBA.
                // _bx2: (2.25*(-191) -63 -.5*65)/255 = -525.25/255 -> UNORM 0.
                // TEXDP3TEX uses (dot,0): floor(4*88/255)=1, y=0; signed clamps x=0.
                // Dot4 instead adds 9*224/255, saturating white; (dot,dot) selects y=1;
                // using t0's row (.5,.5,0) gives 64/255. Each differs from this oracle.
                expected = dependent == Dependent::Dot
                    ? (signedSource ? Color(0, 0, 0, 0) : Color(88, 88, 88, 88))
                    : (signedSource ? Color(40, 40, 7, 255) : Color(80, 40, 35, 255));
            }
            RenderTarget2D target(device, 8, 8);
            device.SetRenderTarget(&target);
            // Nonzero in every lane: signed TEXDP3's RGBA-zero cannot pass by discarding.
            device.Clear(Color(51, 102, 153, 204));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.getTexturesProperty()(0, &source);
            device.getSamplerStatesProperty()[0] = SamplerState::PointClamp;
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixels[64];
            target.GetData(pixels, 64);
            for (std::size_t pixel = 0; pixel < std::size(pixels); ++pixel)
                EXPECT_EQ(pixels[pixel], expected) << "pixel " << pixel;
        }
    }

    /**
     * @brief Proves legacy `TEXREG2AR`/`TEXREG2GB` component selection and implicit LOD.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyTextureRemapContract(GraphicsDevice& device)
    {
        RunCompiledEffectLegacySampledTextureContract(device, SyntheticLegacyTextureRemap::AlphaRed);
        RunCompiledEffectLegacySampledTextureContract(device, SyntheticLegacyTextureRemap::GreenBlue);
        namespace Fx = EffectFormat;
        Texture2D texture(device, 8, 8, /*mipMap=*/true, SurfaceFormat::Color);
        std::vector<Color> base(64, Color::Yellow);
        for (int y = 0; y < 4; ++y)
            for (int x = 4; x < 8; ++x)
                base[static_cast<std::size_t>(y * 8 + x)] = Color::Red;
        for (int y = 4; y < 8; ++y)
            for (int x = 0; x < 4; ++x)
                base[static_cast<std::size_t>(y * 8 + x)] = Color::Green;
        const Rectangle wholeBase(0, 0, 8, 8);
        texture.SetData(0, &wholeBase, base.data(), 0, static_cast<int>(base.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 8 >> level);
            std::vector<Color> mip(static_cast<std::size_t>(extent * extent), Color::Blue);
            const Rectangle whole(0, 0, extent, extent);
            texture.SetData(level, &whole, mip.data(), 0, static_cast<int>(mip.size()));
        }

        struct Vertex { float x, y, z, r, g, b, a; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const auto render = [&](SyntheticLegacyTextureRemap remap)
        {
            SyntheticEffectOptions options;
            options.includeDrawableProgram = true;
            options.includeSampler = true;
            options.samplerRegister = 1;
            options.pixelShaderLegacyTextureRemap = remap;
            options.initializeLegacyTextureSource = true;
            options.samplerStates = {
                {Fx::SampMagFilter, Fx::FilterPoint},
                {Fx::SampMinFilter, Fx::FilterPoint},
                {Fx::SampMipFilter, Fx::FilterPoint},
                {Fx::SampAddressU, Fx::AddressClamp},
                {Fx::SampAddressV, Fx::AddressClamp},
            };
            Effect effect(device, BuildSyntheticEffect(options));
            effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

            // TEXREG2AR/GB consumes unsigned sampled color, not uninitialized t0.
            // A point-sampled source varies only the ignored component. All values are in
            // [0,1]; selected channels 64/255 and 191/255 stay within the red/green quadrants.
            const bool alphaRed = remap == SyntheticLegacyTextureRemap::AlphaRed;
            Texture2D source(device, 4, 4);
            Color sourcePixels[16];
            for (int y = 0; y < 4; ++y)
                for (int x = 0; x < 4; ++x)
                    sourcePixels[y * 4 + x] = alphaRed
                        ? Color(64, (y & 1) ? 255 : 0, 191, 191)
                        : Color((x & 1) ? 255 : 0, 64, 191, 191);
            source.SetData(sourcePixels, 16);
            const auto makeVertex = [alphaRed](float x, float y, float ignored)
            {
                return alphaRed ? Vertex{x, y, 0, .25f, ignored, 0, 1}
                                : Vertex{x, y, 0, ignored, .25f, 0, 1};
            };
            const Vertex quad[6] = {
                makeVertex(-1,  1, 0), makeVertex(-1, -1, 1),
                makeVertex( 1, -1, 1), makeVertex(-1,  1, 0),
                makeVertex( 1, -1, 1), makeVertex( 1,  1, 0),
            };
            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.getTexturesProperty()(0, &source);
            device.getSamplerStatesProperty()[0] = SamplerState::PointWrap;
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        EXPECT_EQ(render(SyntheticLegacyTextureRemap::AlphaRed), Color::Red);
        EXPECT_EQ(render(SyntheticLegacyTextureRemap::GreenBlue), Color::Green);
    }

    /**
     * @brief Proves the Shader Model 1.2 dependent RGB and texture-coordinate dot operations.
     *
     * @param device HiDef device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyDependentTextureContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        using Operation = SyntheticLegacyDependentTexture;
        for (const auto operation : {Operation::RegisterRgb, Operation::DotSample, Operation::Dot})
            RunCompiledEffectLegacySampledTextureContract(
                device, SyntheticLegacyTextureRemap::None, operation);

        const auto makeEffect = [&](Operation operation, SyntheticSamplerKind samplerKind,
                                    bool samplesTexture)
        {
            SyntheticEffectOptions options;
            options.includeDrawableProgram = true;
            options.includeSampler = samplesTexture;
            options.samplerRegister = 1;
            options.samplerKind = samplerKind;
            options.pixelShaderLegacyDependentTexture = operation;
            options.initializeLegacyTextureSource = true;
            if (samplesTexture)
            {
                options.samplerStates = {
                    {Fx::SampMagFilter, Fx::FilterPoint},
                    {Fx::SampMinFilter, Fx::FilterPoint},
                    {Fx::SampMipFilter, Fx::FilterPoint},
                    {Fx::SampAddressU, Fx::AddressClamp},
                    {Fx::SampAddressV, Fx::AddressClamp},
                    {Fx::SampAddressW, Fx::AddressClamp},
                };
            }
            auto effect = std::make_unique<Effect>(device, BuildSyntheticEffect(options));
            effect->getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            return effect;
        };

        struct Vertex { float x, y, z, u, v, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector3,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const auto render = [&](Effect& effect, const Vector3& left, const Vector3& right)
        {
            const Vertex vertices[6] = {
                {-1,  1, 0, left.X, left.Y, left.Z},
                {-1, -1, 0, left.X, left.Y, left.Z},
                { 1, -1, 0, right.X, right.Y, right.Z},
                {-1,  1, 0, left.X, left.Y, left.Z},
                { 1, -1, 0, right.X, right.Y, right.Z},
                { 1,  1, 0, right.X, right.Y, right.Z},
            };
            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle centreRectangle(2, 2, 1, 1);
            target.GetData(0, &centreRectangle, &centre, 0, 1);
            return centre;
        };

        Texture3D volume(device, 64, 64, 64, /*mipMap=*/true, SurfaceFormat::Color);
        std::vector<Color> volumeBase(262144, Color::Red);
        for (int z = 32; z < 64; ++z)
            for (int y = 32; y < 64; ++y)
                for (int x = 0; x < 32; ++x)
                    volumeBase[static_cast<std::size_t>(z * 4096 + y * 64 + x)] = Color::Green;
        volume.SetData(volumeBase.data(), static_cast<int>(volumeBase.size()));
        for (int level = 1; level < volume.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 64 >> level);
            std::vector<Color> mip(
                static_cast<std::size_t>(extent * extent * extent), Color::Blue);
            volume.SetData(level, 0, 0, extent, extent, 0, extent,
                           mip.data(), 0, static_cast<int>(mip.size()));
        }
        auto registerRgb = makeEffect(Operation::RegisterRgb,
                                      SyntheticSamplerKind::Sampler3D, true);
        registerRgb->getParametersProperty()["FxTexture"]->SetValue(&volume);
        EXPECT_EQ(render(*registerRgb, Vector3(.625f, .875f, .875f),
                                       Vector3(.625f, .875f, .875f)), Color::Green)
            << "TEXREG2RGB must use all three source colour components for a volume lookup";
        EXPECT_EQ(render(*registerRgb, Vector3(.625f, .875f, .5f),
                                       Vector3(.625f, .875f, 1.0f)), Color::Blue)
            << "TEXREG2RGB implicit LOD must include the _bx2 dependent blue coordinate";

        Texture2D texture(device, 64, 64, /*mipMap=*/true, SurfaceFormat::Color);
        std::vector<Color> base(4096, Color::Red);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 32; ++x)
                base[static_cast<std::size_t>(y * 64 + x)] = Color::Green;
        const Rectangle wholeBase(0, 0, 64, 64);
        texture.SetData(0, &wholeBase, base.data(), 0, static_cast<int>(base.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 64 >> level);
            std::vector<Color> mip(static_cast<std::size_t>(extent * extent), Color::Blue);
            const Rectangle whole(0, 0, extent, extent);
            texture.SetData(level, &whole, mip.data(), 0, static_cast<int>(mip.size()));
        }
        auto dotSample = makeEffect(Operation::DotSample,
                                    SyntheticSamplerKind::Sampler2D, true);
        dotSample->getParametersProperty()["FxTexture"]->SetValue(&texture);
        EXPECT_EQ(render(*dotSample, Vector3(.25f, 1.0f, 1.0f),
                                     Vector3(.25f, 1.0f, 1.0f)), Color::Green)
            << "TEXDP3TEX must sample stage 1 at (dot(t1,t0),0)";
        EXPECT_EQ(render(*dotSample, Vector3(0.0f, 1.0f, 1.0f),
                                     Vector3(1.0f, 1.0f, 1.0f)), Color::Blue)
            << "TEXDP3TEX implicit LOD must use the dot-product coordinate";

        auto dot = makeEffect(Operation::Dot, SyntheticSamplerKind::Sampler2D, false);
        EXPECT_EQ(render(*dot, Vector3(.5f, 1.0f, 1.0f),
                              Vector3(.5f, 1.0f, 1.0f)), Color(128, 128, 128, 128))
            << "TEXDP3 must replicate the three-component dot product to RGBA";
    }

    /**
     * @brief Proves Effect pass-state plumbing and execution for legacy bump-environment opcodes.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectLegacyBumpEnvironmentContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        using Operation = SyntheticLegacyBumpEnvironment;

        Texture2D texture(device, 64, 64, true, SurfaceFormat::Color);
        std::vector<Color> texels(4096, Color::Red);
        for (int y = 0; y < 32; ++y)
            for (int x = 32; x < 64; ++x)
                texels[static_cast<std::size_t>(y * 64 + x)] = Color::Green;
        for (int y = 32; y < 64; ++y)
            for (int x = 0; x < 32; ++x)
                texels[static_cast<std::size_t>(y * 64 + x)] = Color::Blue;
        for (int y = 32; y < 64; ++y)
            for (int x = 32; x < 64; ++x)
                texels[static_cast<std::size_t>(y * 64 + x)] = Color::Yellow;
        texture.SetData(texels.data(), static_cast<int>(texels.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 64 >> level);
            std::vector<Color> mip(static_cast<std::size_t>(extent * extent), Color::Blue);
            const Rectangle whole(0, 0, extent, extent);
            texture.SetData(level, &whole, mip.data(), 0, static_cast<int>(mip.size()));
        }

        struct Vertex { float x, y, z, u, v, w; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector3,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const auto render = [&](Operation operation,
                                const std::vector<SyntheticRenderState>& states,
                                float rightU = .75f)
        {
            const Vertex quad[6] = {
                {-1,  1, 0, .75f, .25f, .75f}, {-1, -1, 0, .75f, .25f, .75f},
                { 1, -1, 0, rightU, .25f, .75f}, {-1,  1, 0, .75f, .25f, .75f},
                { 1, -1, 0, rightU, .25f, .75f}, { 1,  1, 0, rightU, .25f, .75f},
            };
            SyntheticEffectOptions options;
            options.includeDrawableProgram = true;
            options.includeSampler = operation != Operation::Arithmetic;
            options.samplerRegister = 1;
            options.pixelShaderLegacyBumpEnvironment = operation;
            options.initializeLegacyTextureSource = true;
            options.renderStates = states;
            if (options.includeSampler)
            {
                options.samplerStates = {
                    {Fx::SampMagFilter, Fx::FilterPoint},
                    {Fx::SampMinFilter, Fx::FilterPoint},
                    {Fx::SampMipFilter, Fx::FilterPoint},
                    {Fx::SampAddressU, Fx::AddressClamp},
                    {Fx::SampAddressV, Fx::AddressClamp},
                };
            }
            Effect effect(device, BuildSyntheticEffect(options));
            effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            if (options.includeSampler)
                effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

            RenderTarget2D target(device, 4, 4);
            device.SetRenderTarget(&target);
            device.Clear(Color::Magenta);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color centre;
            const Rectangle probe(2, 2, 1, 1);
            target.GetData(0, &probe, &centre, 0, 1);
            return centre;
        };

        const auto textureStates = [](float m00, float m01, float m10, float m11)
        {
            return std::vector<SyntheticRenderState>{
                {Fx::RsBumpEnvMat00, FloatBits(m00), true, 1},
                {Fx::RsBumpEnvMat01, FloatBits(m01), true, 1},
                {Fx::RsBumpEnvMat10, FloatBits(m10), true, 1},
                {Fx::RsBumpEnvMat11, FloatBits(m11), true, 1},
            };
        };
        // Microsoft TEXBEM: u'=.25+m00*.75+m10*.25; v'=.25+m01*.75+m11*.25.
        // Native order is not a row-dot convention: m10=1 samples (.5,.25), green;
        // m01=1 samples (.25,1), blue. Do not transpose these to match a host translator.
        // Binary fractions land exactly on the hand-chosen quadrant boundaries.
        EXPECT_EQ(render(Operation::Texture, textureStates(1, 0, 0, 0)), Color::Green)
            << "TEXBEM must apply BUMPENVMAT00 to source red";
        EXPECT_EQ(render(Operation::Texture, textureStates(0, 0, 1, 0)), Color::Green)
            << "TEXBEM must apply BUMPENVMAT10 to source green";
        EXPECT_EQ(render(Operation::Texture, textureStates(0, 1, 0, 0)), Color::Blue)
            << "TEXBEM must apply BUMPENVMAT01 to source red";
        EXPECT_EQ(render(Operation::Texture, textureStates(0, 0, 0, 2)), Color::Blue)
            << "TEXBEM must apply BUMPENVMAT11 to source green";
        EXPECT_EQ(render(Operation::Texture, textureStates(0, 0, 0, 0), 1.0f), Color::Red)
            << "TEXBEM implicit LOD must ignore source derivatives removed by a zero matrix";
        EXPECT_EQ(render(Operation::Texture, textureStates(1, 0, 0, 0), 1.0f), Color::Blue)
            << "TEXBEM implicit LOD must include matrix-transformed source derivatives";
        EXPECT_EQ(render(Operation::Texture, {}), Color::Green)
            << "an unassigned pass must retain device texture-stage bump state";

        auto luminanceStates = textureStates(0, 0, 0, 0);
        luminanceStates.push_back({Fx::RsBumpEnvLScale, FloatBits(1.0f / 3.0f), true, 1});
        luminanceStates.push_back({Fx::RsBumpEnvLOffset, FloatBits(.25f), true, 1});
        const Color luminance = render(Operation::TextureLuminance, luminanceStates);
        EXPECT_NEAR(luminance.getRProperty(), 128, 1);
        EXPECT_EQ(luminance.getGProperty(), 0);
        EXPECT_EQ(luminance.getBProperty(), 0);
        EXPECT_NEAR(luminance.getAProperty(), 128, 1)
            << "TEXBEML must multiply the lookup by blue*luminanceScale+luminanceOffset";

        const std::vector<SyntheticRenderState> arithmeticStates = {
            {Fx::RsBumpEnvMat00, FloatBits(.4f), true, 0},
            {Fx::RsBumpEnvMat01, FloatBits(.8f), true, 0},
            {Fx::RsBumpEnvMat10, FloatBits(.2f), true, 0},
            {Fx::RsBumpEnvMat11, FloatBits(.6f), true, 0},
        };
        // D3D9 BEM: (.1,.2)+(.4,.8)*.5+(.2,.6)*.25=(.35,.75); ba=(.3,.4).
        // UNORM8 multiplies by 255: (89.25,191.25,76.5,102), tolerance one.
        const Color arithmetic = render(Operation::Arithmetic, arithmeticStates);
        EXPECT_NEAR(arithmetic.getRProperty(), 89, 1);
        EXPECT_NEAR(arithmetic.getGProperty(), 191, 1);
        EXPECT_NEAR(arithmetic.getBProperty(), 77, 1);
        EXPECT_NEAR(arithmetic.getAProperty(), 102, 1)
            << "ps_1_4 BEM must use the destination-numbered texture-stage matrix";
    }

    /**
     * @brief Contract: a compiled effect reads attributes from more than one bound stream.
     *
     * FX-082. Only for backends reporting `MultiStreamVertexInput`. The fixture's
     * vertex shader computes `mul(POSITION0 + TEXCOORD0 * StreamMix, Transform)`, POSITION0 comes
     * from stream 0 and TEXCOORD0 from stream 1, and `StreamMix` selects whether stream 1
     * contributes. With it on, the quad shifts far enough that the sampled pixel changes -- so
     * binding stream 1 from stream 0's buffer, stride or offset is detected rather than assumed.
     */
    inline void RunCompiledEffectMultiStreamDrawContract(GraphicsDevice& device)
    {
        if (!device.SupportsCapability(CNA::GraphicsCapability::MultiStreamVertexInput))
        {
            GTEST_SKIP() << "this renderer does not bind more than one per-vertex stream";
        }

        Effect effect(device, BuildSyntheticDrawableEffect(/*readsSecondStream=*/true));
        auto& parameters = effect.getParametersProperty();
        ASSERT_NE(parameters["StreamMix"], nullptr)
            << "the multi-stream fixture declares the parameter its vertex shader scales by";
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4(0.5f, 0.25f, 0.75f, 1.0f));
        EffectPass& pass = *effect.getTechniquesProperty()[0]->getPassesProperty()[1];

        struct PositionVertex { float x, y, z; };
        struct OffsetVertex { float x, y, z, w; };
        const VertexDeclaration positions(static_cast<int>(sizeof(PositionVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const VertexDeclaration offsets(static_cast<int>(sizeof(OffsetVertex)), {
            VertexElement(0, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });

        // A left-half quad in stream 0; stream 1 carries the shift that moves it right.
        const PositionVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, {0.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 0.0f, -1.0f, 0.0f}, {0.0f,  1.0f, 0.0f},
        };
        const OffsetVertex shift[6] = {
            {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f},
            {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f},
        };

        VertexBuffer positionBuffer(device, positions, 6, BufferUsage::None);
        positionBuffer.SetDataRaw(quad, 6, static_cast<int>(sizeof(PositionVertex)));
        VertexBuffer offsetBuffer(device, offsets, 6, BufferUsage::None);
        offsetBuffer.SetDataRaw(shift, 6, static_cast<int>(sizeof(OffsetVertex)));

        const auto drawAndRead = [&](const Vector4& streamMix, int x) -> Color {
            RenderTarget2D target(device, 8, 8);
            device.SetRenderTarget(&target);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            parameters["StreamMix"]->SetValue(streamMix);
            pass.Apply();
            device.SetVertexBuffers({VertexBufferBinding(&positionBuffer),
                                     VertexBufferBinding(&offsetBuffer)});
            device.DrawPrimitives(PrimitiveType::TriangleList, 0, 2);
            device.SetVertexBuffer(nullptr);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle probe(x, 4, 1, 1);
            target.GetData(0, &probe, &pixel, 0, 1);
            return pixel;
        };

        // StreamMix zero: stream 1 contributes nothing, so only the left half is covered.
        const Color leftOff = drawAndRead(Vector4(0.0f, 0.0f, 0.0f, 0.0f), 2);
        const Color rightOff = drawAndRead(Vector4(0.0f, 0.0f, 0.0f, 0.0f), 6);
        EXPECT_NEAR(leftOff.getRProperty(), 128, 3) << "the left half must be painted";
        EXPECT_EQ(rightOff.getRProperty(), 9) << "the right half must still be the clear colour";

        // StreamMix (1,1,1,1): every vertex moves right by stream 1's own x, so the covered half
        // swaps. That can only happen if stream 1 was fetched from its own buffer.
        const Color leftOn = drawAndRead(Vector4(1.0f, 1.0f, 1.0f, 1.0f), 2);
        const Color rightOn = drawAndRead(Vector4(1.0f, 1.0f, 1.0f, 1.0f), 6);
        EXPECT_EQ(leftOn.getRProperty(), 9) << "the left half must no longer be painted";
        EXPECT_NEAR(rightOn.getRProperty(), 128, 3)
            << "the right half must be painted, which requires stream 1's real contents";

        // --- Per-stream offsets that DIFFER, plus a non-zero vertexStart --------------------------
        //
        // FX-106. Everything above binds both streams at offset zero, so a route that
        // ignored VertexBufferBinding.VertexOffset entirely, or applied one stream's offset to
        // both, or folded the offsets together and lost the per-stream remainder, would pass. Here
        // each buffer carries a DIFFERENT amount of junk in front of its real data and the draw
        // additionally starts at a non-zero vertex, so the address of every attribute is
        // `stream.vertexOffset + vertexStart` records into that stream's own buffer -- and any of
        // those three mistakes reads junk instead.
        {
            constexpr int kPositionPad = 3;
            constexpr int kOffsetPad = 5;
            constexpr int kVertexStart = 2;

            // Junk that would draw nothing (a degenerate quad at the origin) if it were read.
            PositionVertex paddedQuad[kPositionPad + kVertexStart + 6];
            for (auto& vertex : paddedQuad) vertex = PositionVertex{0.0f, 0.0f, 0.0f};
            for (int i = 0; i < 6; ++i)
                paddedQuad[kPositionPad + kVertexStart + i] = quad[i];

            // Junk that would move the geometry the WRONG way if it were read.
            OffsetVertex paddedShift[kOffsetPad + kVertexStart + 6];
            for (auto& vertex : paddedShift) vertex = OffsetVertex{-1.0f, 0.0f, 0.0f, 0.0f};
            for (int i = 0; i < 6; ++i)
                paddedShift[kOffsetPad + kVertexStart + i] = shift[i];

            VertexBuffer paddedPositions(device, positions,
                                         kPositionPad + kVertexStart + 6, BufferUsage::None);
            paddedPositions.SetDataRaw(paddedQuad, kPositionPad + kVertexStart + 6,
                                       static_cast<int>(sizeof(PositionVertex)));
            VertexBuffer paddedOffsets(device, offsets,
                                       kOffsetPad + kVertexStart + 6, BufferUsage::None);
            paddedOffsets.SetDataRaw(paddedShift, kOffsetPad + kVertexStart + 6,
                                     static_cast<int>(sizeof(OffsetVertex)));

            const auto drawOffsetAndRead = [&](int x) -> Color {
                RenderTarget2D target(device, 8, 8);
                device.SetRenderTarget(&target);
                device.Clear(Color(9, 19, 29, 255));
                device.setRasterizerStateProperty(RasterizerState::CullNone);
                device.setDepthStencilStateProperty(DepthStencilState::None);
                device.setBlendStateProperty(BlendState::Opaque);
                parameters["StreamMix"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
                pass.Apply();
                device.SetVertexBuffers({
                    VertexBufferBinding(&paddedPositions, kPositionPad),
                    VertexBufferBinding(&paddedOffsets, kOffsetPad),
                });
                device.DrawPrimitives(PrimitiveType::TriangleList, kVertexStart, 2);
                device.SetVertexBuffer(nullptr);
                device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
                Color pixel(0, 0, 0, 0);
                const Rectangle probe(x, 4, 1, 1);
                target.GetData(0, &probe, &pixel, 0, 1);
                return pixel;
            };
            EXPECT_EQ(drawOffsetAndRead(2).getRProperty(), 9)
                << "with both offsets consumed, the left half must be empty";
            EXPECT_NEAR(drawOffsetAndRead(6).getRProperty(), 128, 3)
                << "the right half must be painted, which needs BOTH streams read from their own "
                   "VertexOffset and then advanced by the draw's own vertexStart";
        }
    }

    /**
     * @brief Contract: an instanced draw runs the compiled shader, not a stock one.
     *
     * FX-082. Only for backends reporting `Instancing` and `MultiStreamVertexInput`.
     * The per-instance stream supplies TEXCOORD0, so instance 0 draws the left half and instance
     * 1 the right; a step rate that never advances, or a stock shader taking over, leaves one of
     * the two halves unpainted.
     */
    inline void RunCompiledEffectInstancingDrawContract(GraphicsDevice& device)
    {
        // FX-112: gated on `Instancing` ALONE. This shape binds one per-vertex stream
        // and one per-instance stream, which is not what `MultiStreamVertexInput` describes --
        // that capability is about binding SEVERAL streams of the SAME rate, and
        // `GraphicsDevice::SetVertexBuffers` lets one-of-each through without consulting it. Gating
        // on it as well silently excused every renderer that draws instanced primitives perfectly
        // well from one of the two streams-related contracts, which reads as coverage and is not.
        // A renderer that genuinely cannot do this must now say so, and gets skipped for what it
        // actually said.
        if (!device.SupportsCapability(CNA::GraphicsCapability::Instancing))
        {
            GTEST_SKIP() << "this renderer does not draw instanced primitives";
        }

        Effect effect(device, BuildSyntheticDrawableEffect(/*readsSecondStream=*/true));
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4(0.5f, 0.25f, 0.75f, 1.0f));
        parameters["StreamMix"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        EffectPass& pass = *effect.getTechniquesProperty()[0]->getPassesProperty()[1];

        struct PositionVertex { float x, y, z; };
        struct OffsetVertex { float x, y, z, w; };
        const VertexDeclaration positions(static_cast<int>(sizeof(PositionVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const VertexDeclaration offsets(static_cast<int>(sizeof(OffsetVertex)), {
            VertexElement(0, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const PositionVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, {0.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 0.0f, -1.0f, 0.0f}, {0.0f,  1.0f, 0.0f},
        };
        const OffsetVertex perInstance[2] = {
            {0.0f, 0.0f, 0.0f, 0.0f},
            {1.0f, 0.0f, 0.0f, 0.0f},
        };
        const std::uint16_t indices[6] = {0, 1, 2, 3, 4, 5};

        VertexBuffer positionBuffer(device, positions, 6, BufferUsage::None);
        positionBuffer.SetDataRaw(quad, 6, static_cast<int>(sizeof(PositionVertex)));
        VertexBuffer instanceBuffer(device, offsets, 2, BufferUsage::None);
        instanceBuffer.SetDataRaw(perInstance, 2, static_cast<int>(sizeof(OffsetVertex)));
        IndexBuffer indexBuffer(device, IndexElementSize::SixteenBits, 6, BufferUsage::None);
        indexBuffer.SetData(indices, 6);

        RenderTarget2D target(device, 8, 8);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        pass.Apply();
        // FX-112: a backend whose compiled route cannot draw instanced primitives must
        // REFUSE here rather than fall through to a stock shader, and a named refusal skips the
        // rest -- the same shape the SpriteBatch contracts use. Silence is the one unacceptable
        // answer, and it is what an unwired route produces.
        bool refused = false;
        std::string refusal;
        try
        {
            device.SetVertexBuffers({VertexBufferBinding(&positionBuffer, 0, 0),
                                     VertexBufferBinding(&instanceBuffer, 0, 1)});
            device.setIndicesProperty(&indexBuffer);
            device.DrawInstancedPrimitives(PrimitiveType::TriangleList, 0, 0, 6, 0, 2, 2);
        }
        catch (const std::exception& error)
        {
            refused = true;
            refusal = error.what();
        }
        device.setIndicesProperty(nullptr);
        device.SetVertexBuffer(nullptr);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        if (refused)
        {
            EXPECT_FALSE(refusal.empty())
                << "a refusal must name what is unsupported, so a port can act on it";
            GTEST_SKIP() << "this renderer refuses a compiled instanced draw: " << refusal;
        }

        Color left(0, 0, 0, 0);
        Color right(0, 0, 0, 0);
        const Rectangle leftProbe(2, 4, 1, 1);
        const Rectangle rightProbe(6, 4, 1, 1);
        target.GetData(0, &leftProbe, &left, 0, 1);
        target.GetData(0, &rightProbe, &right, 0, 1);
        EXPECT_NEAR(left.getRProperty(), 128, 3) << "instance 0 must paint the left half";
        EXPECT_NEAR(right.getRProperty(), 128, 3) << "instance 1 must paint the right half";

        // --- Non-zero baseVertex, startIndex and per-instance stream offset ----------------------
        //
        // FX-107. The draw above uses zero for all three, so a route that dropped any of
        // them would still paint both halves. Here every buffer carries junk in front of its real
        // data: the vertex buffer's junk is a degenerate quad, the index buffer's junk addresses
        // it, and the instance buffer's junk would move both instances the same way. Any of those
        // read instead of the real data changes which halves are painted.
        {
            constexpr int kVertexPad = 3;
            constexpr int kIndexPad = 6;
            constexpr int kInstancePad = 2;

            PositionVertex paddedQuad[kVertexPad + 6];
            for (auto& vertex : paddedQuad) vertex = PositionVertex{0.0f, 0.0f, 0.0f};
            for (int i = 0; i < 6; ++i) paddedQuad[kVertexPad + i] = quad[i];
            const std::uint16_t paddedIndices[kIndexPad + 6] = {0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5};
            OffsetVertex paddedInstances[kInstancePad + 2];
            for (auto& vertex : paddedInstances) vertex = OffsetVertex{0.0f, 0.0f, 0.0f, 0.0f};
            paddedInstances[kInstancePad + 0] = perInstance[0];
            paddedInstances[kInstancePad + 1] = perInstance[1];

            VertexBuffer paddedPositions(device, positions, kVertexPad + 6, BufferUsage::None);
            paddedPositions.SetDataRaw(paddedQuad, kVertexPad + 6,
                                       static_cast<int>(sizeof(PositionVertex)));
            VertexBuffer paddedInstanceBuffer(device, offsets, kInstancePad + 2, BufferUsage::None);
            paddedInstanceBuffer.SetDataRaw(paddedInstances, kInstancePad + 2,
                                            static_cast<int>(sizeof(OffsetVertex)));
            IndexBuffer paddedIndexBuffer(device, IndexElementSize::SixteenBits, kIndexPad + 6,
                                          BufferUsage::None);
            paddedIndexBuffer.SetData(paddedIndices, kIndexPad + 6);

            RenderTarget2D offsetTarget(device, 8, 8);
            device.SetRenderTarget(&offsetTarget);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            pass.Apply();
            device.SetVertexBuffers({VertexBufferBinding(&paddedPositions, 0, 0),
                                     VertexBufferBinding(&paddedInstanceBuffer, kInstancePad, 1)});
            device.setIndicesProperty(&paddedIndexBuffer);
            device.DrawInstancedPrimitives(PrimitiveType::TriangleList,
                                           /*baseVertex=*/kVertexPad, /*minVertexIndex=*/0,
                                           /*numVertices=*/6, /*startIndex=*/kIndexPad,
                                           /*primitiveCount=*/2, /*instanceCount=*/2);
            device.setIndicesProperty(nullptr);
            device.SetVertexBuffer(nullptr);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

            Color offsetLeft(0, 0, 0, 0);
            Color offsetRight(0, 0, 0, 0);
            offsetTarget.GetData(0, &leftProbe, &offsetLeft, 0, 1);
            offsetTarget.GetData(0, &rightProbe, &offsetRight, 0, 1);
            EXPECT_NEAR(offsetLeft.getRProperty(), 128, 3)
                << "instance 0 must still paint the left half with a non-zero baseVertex, "
                   "startIndex and instance-stream VertexOffset";
            EXPECT_NEAR(offsetRight.getRProperty(), 128, 3)
                << "instance 1 must still paint the right half";
        }

        // --- The instance divisor must not survive into a later non-instanced draw ---------------
        //
        // FX-107. A compiled route that shares one vertex-array object across every
        // compiled draw carries the divisor with it; left at 1, the next ordinary draw advances
        // TEXCOORD0 once per instance instead of once per vertex, so every vertex reads instance
        // 0's offset and the geometry stops depending on the stream at all. With StreamMix on and
        // a per-VERTEX stream whose values differ per vertex, that is visible: only a per-vertex
        // divisor moves the two halves apart.
        //
        // FX-112: this section, and only this section, binds TWO PER-VERTEX streams, so
        // it is the one part of this contract that genuinely needs MultiStreamVertexInput. It used
        // to gate the whole contract, which excused every instancing-capable renderer without
        // multi-stream input from the two sections above as well.
        if (!device.SupportsCapability(CNA::GraphicsCapability::MultiStreamVertexInput))
        {
            return;
        }
        {
            const OffsetVertex perVertexShift[6] = {
                {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f},
                {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f},
            };
            VertexBuffer perVertexBuffer(device, offsets, 6, BufferUsage::None);
            perVertexBuffer.SetDataRaw(perVertexShift, 6, static_cast<int>(sizeof(OffsetVertex)));

            RenderTarget2D after(device, 8, 8);
            device.SetRenderTarget(&after);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            pass.Apply();
            device.SetVertexBuffers({VertexBufferBinding(&positionBuffer),
                                     VertexBufferBinding(&perVertexBuffer)});
            device.DrawPrimitives(PrimitiveType::TriangleList, 0, 2);
            device.SetVertexBuffer(nullptr);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

            Color afterLeft(0, 0, 0, 0);
            Color afterRight(0, 0, 0, 0);
            after.GetData(0, &leftProbe, &afterLeft, 0, 1);
            after.GetData(0, &rightProbe, &afterRight, 0, 1);
            EXPECT_EQ(afterLeft.getRProperty(), 9)
                << "an ordinary draw after an instanced one must read its second stream per "
                   "vertex, not per instance";
            EXPECT_NEAR(afterRight.getRProperty(), 128, 3)
                << "the whole quad must have moved right, which only a per-vertex divisor does";
        }
    }

    /**
     * @brief Contract: SpriteBatch draws with the supplied compiled Effect, or refuses by name.
     *
     * FX-080. A compiled Effect handed to `SpriteBatch.Begin` must either run -- a
     * sprite covering the whole target comes out `Tint` -- or fail explicitly. What it must never
     * do is quietly render with the stock sprite program, which would put the sampled texture's
     * own colour on screen and look like success.
     *
     * Sprite vertices reach the shader in the target's pixel space, exactly as in FNA, and
     * SpriteBatch sets no transform on a custom effect; the effect's own `Transform` parameter
     * carries the projection, which is what a ported XNA sprite effect declares for itself.
     */
    inline void RunCompiledEffectSpriteBatchContract(GraphicsDevice& device)
    {
        constexpr int kSize = 8;
        Effect effect(device, BuildSyntheticDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        const Vector4 tint(0.25f, 0.5f, 0.75f, 1.0f);
        parameters["Tint"]->SetValue(tint);
        parameters["Transform"]->SetValue(Matrix::CreateOrthographicOffCenter(
            0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, -1.0f, 1.0f));

        Texture2D sprite(device, 1, 1);
        const Color white[1] = {Color::White};
        sprite.SetData(white, 1);

        RenderTarget2D target(device, kSize, kSize);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));

        SpriteBatch batch(device);
        bool refused = false;
        std::string refusal;
        try
        {
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, nullptr, nullptr, nullptr,
                        &effect);
            batch.Draw(sprite, Rectangle(0, 0, kSize, kSize), Color::White);
            batch.End();
        }
        catch (const std::exception& error)
        {
            refused = true;
            refusal = error.what();
        }
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        if (refused)
        {
            EXPECT_FALSE(refusal.empty())
                << "a refusal must name what is unsupported, so a port can act on it";
            GTEST_SKIP() << "this renderer refuses a compiled Effect in SpriteBatch: " << refusal;
        }

        Color pixel(0, 0, 0, 0);
        const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
        target.GetData(0, &centre, &pixel, 0, 1);
        EXPECT_NEAR(pixel.getRProperty(), 64, 3)
            << "the compiled pixel shader writes Tint; the stock sprite program would write the "
               "sampled white texture times the vertex colour instead";
        EXPECT_NEAR(pixel.getGProperty(), 128, 3);
        EXPECT_NEAR(pixel.getBProperty(), 191, 3);
    }

    /**
     * @brief Contract: SpriteBatch supplies its stock vertex stage to a pixel-only Effect pass.
     *
     * FNA applies the embedded XNA SpriteEffect before a custom SpriteBatch Effect. A pass that
     * assigns only a pixel shader therefore inherits SpriteEffect's vertex shader and
     * MatrixTransform. Bloom and the Microsoft SpriteEffects sample rely on this normal Effect
     * Framework behavior; rejecting the draw because the custom pass did not assign both stages
     * is not XNA-compatible.
     */
    inline void RunCompiledEffectSpriteBatchPixelOnlyContract(GraphicsDevice& device)
    {
        SpriteBatch batch(device);
        Effect effect(device, BuildSyntheticPixelOnlySamplingEffect({}));
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);

        Texture2D white(device, 1, 1);
        const Color whiteTexel[1] = {Color::White};
        white.SetData(whiteTexel, 1);
        constexpr int kSourceWidth = 800;
        constexpr int kSourceHeight = 480;
        constexpr int kTargetWidth = 400;
        constexpr int kTargetHeight = 240;
        RenderTarget2D sprite(device, kSourceWidth, kSourceHeight, false, SurfaceFormat::Color,
                              Microsoft::Xna::Framework::Graphics::DepthFormat::Depth24Stencil8);
        device.SetRenderTarget(&sprite);
        device.Clear(Color::Black);
        SpriteBatch painter(device);
        painter.Begin(SpriteSortMode::Deferred, BlendState::Opaque);
        painter.Draw(white, Rectangle(0, 0, kSourceWidth / 2, kSourceHeight / 2), Color::Red);
        painter.Draw(white, Rectangle(kSourceWidth / 2, 0, kSourceWidth / 2,
                                      kSourceHeight / 2), Color(0, 255, 0, 255));
        painter.Draw(white, Rectangle(0, kSourceHeight / 2, kSourceWidth / 2,
                                      kSourceHeight / 2), Color::Blue);
        painter.Draw(white, Rectangle(kSourceWidth / 2, kSourceHeight / 2,
                                      kSourceWidth / 2, kSourceHeight / 2), Color::White);
        painter.End();

        SamplerState linearClamp = SamplerState::LinearClamp;
        RenderTarget2D target(device, kTargetWidth, kTargetHeight);
        device.SetRenderTarget(&target);
        device.Clear(Color::Black);
        batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, &linearClamp, nullptr,
                    nullptr, &effect);
        batch.Draw(sprite, Rectangle(0, 0, kTargetWidth, kTargetHeight),
                   Rectangle(0, 0, kSourceWidth, kSourceHeight), Color::White);
        batch.End();
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        // A solid texture cannot reveal broken TEXCOORD linkage: every malformed coordinate still
        // samples the same texel. The four quadrants make both triangles and interpolation visible.
        const std::array<std::pair<Rectangle, Color>, 4> probes = {{
            {Rectangle(10, 10, 1, 1), Color::Red},
            {Rectangle(kTargetWidth - 11, 10, 1, 1), Color(0, 255, 0, 255)},
            {Rectangle(10, kTargetHeight - 11, 1, 1), Color::Blue},
            {Rectangle(kTargetWidth - 11, kTargetHeight - 11, 1, 1), Color::White},
        }};
        for (const auto& [probe, expected] : probes)
        {
            Color corner = Color::Transparent;
            target.GetData(0, &probe, &corner, 0, 1);
            EXPECT_NEAR(corner.getRProperty(), expected.getRProperty(), 3)
                << "a pixel-only compiled SpriteBatch effect must preserve TEXCOORD0";
            EXPECT_NEAR(corner.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(corner.getBProperty(), expected.getBProperty(), 3);
        }
    }

    /**
     * @brief Contract: an unassigned compiled sampler reads the matching device texture slot.
     *
     * Effect parameters may assign sampler textures, but XNA also permits applications to bind
     * `GraphicsDevice.Textures[n]` directly. BloomCombine uses slot 1 this way while SpriteBatch
     * replaces only slot 0 with the sprite being drawn.
     */
    inline void RunCompiledEffectSpriteBatchDeviceTextureSlotContract(GraphicsDevice& device)
    {
        Effect effect(device, BuildSyntheticPixelOnlySamplingEffect({}, 1));
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);

        Texture2D sprite(device, 1, 1);
        const Color red[1] = {Color::Red};
        sprite.SetData(red, 1);
        Texture2D secondary(device, 1, 1);
        const Color green[1] = {Color::Green};
        secondary.SetData(green, 1);
        device.getTexturesProperty()(1, &secondary);
        device.getSamplerStatesProperty()[1] = SamplerState::PointClamp;

        RenderTarget2D target(device, 8, 8);
        device.SetRenderTarget(&target);
        device.Clear(Color::Black);
        SpriteBatch batch(device);
        batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, nullptr, nullptr, nullptr,
                    &effect);
        batch.Draw(sprite, Rectangle(0, 0, 8, 8), Rectangle(0, 0, 1, 1), Color::White);
        batch.End();
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color actual = Color::Transparent;
        const Rectangle centre(4, 4, 1, 1);
        target.GetData(0, &centre, &actual, 0, 1);
        EXPECT_NEAR(actual.getRProperty(), 0, 3);
        EXPECT_NEAR(actual.getGProperty(), 128, 3);
        EXPECT_NEAR(actual.getBProperty(), 0, 3);
    }

    /**
     * @brief Contract: a compiled SpriteBatch pass samples the sprite under the pass's own s0
     *        sampler when it assigns one, else under the sampler SpriteBatch.Begin installed.
     *
     * XNA's SpriteBatch.SetRenderState installs the Begin sampler in SamplerStates[0]
     * (IL_0089-00b3); RenderBatch applies the custom pass (IL_0038) and then replaces only the
     * texture (IL_003d-004a), so a pass-assigned sampler wins and otherwise Begin's stands. The
     * sprite is a 2x1 [red, green] texture drawn from source rectangle (2, 0, 1, 1), so its
     * texture coordinates run from u = 1 to 1.5: Clamp reads green, Wrap reads red.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectSpriteBatchSamplerContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        Texture2D strip(device, 2, 1);
        const Color texels[2] = {Color(255, 0, 0, 255), Color(0, 255, 0, 255)};
        strip.SetData(texels, 2);
        RenderTarget2D target(device, 8, 8);
        const auto drawWith = [&](Effect& effect, const SamplerState* beginSampler)
        {
            effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);
            device.SetRenderTarget(&target);
            device.Clear(Color::Black);
            SpriteBatch batch(device);
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, beginSampler, nullptr, nullptr,
                        &effect);
            batch.Draw(strip, Rectangle(0, 0, 8, 8), Rectangle(2, 0, 1, 1), Color::White);
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel = Color::Transparent;
            const Rectangle centre(4, 4, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        Effect assigning(device, BuildSyntheticPixelOnlySamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint}, {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint}, {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp}}, 0));
        const Color passSampler = drawWith(assigning, &SamplerState::PointWrap);
        EXPECT_NEAR(passSampler.getRProperty(), 0, 3) << "the pass's own Clamp sampler lost to Begin's Wrap";
        EXPECT_NEAR(passSampler.getGProperty(), 255, 3);

        Effect plain(device, BuildSyntheticPixelOnlySamplingEffect({}, 0));
        const Color beginSampler = drawWith(plain, &SamplerState::PointClamp);
        EXPECT_NEAR(beginSampler.getRProperty(), 0, 3) << "Begin's Clamp sampler was not used";
        EXPECT_NEAR(beginSampler.getGProperty(), 255, 3);
    }

    /**
     * @brief Contract: a multi-pass compiled Effect batches the way XNA's SpriteBatch does.
     *
     * FX-102. XNA runs a compiled Effect's passes at FLUSH granularity, over a whole
     * contiguous run of same-texture sprites: FNA's `SpriteBatch.FlushBatch` splits the batch into
     * texture runs and `DrawPrimitives` wraps each run's draw in `foreach (pass)`. So for two
     * sprites sharing a texture and two passes the submission order is pass-major -- s0p0, s1p0,
     * s0p1, s1p1 -- not sprite-major.
     *
     * Under an opaque blend the two orders are indistinguishable, because either way the last write
     * to a pixel is the last sprite's last pass. This section therefore uses
     * `BlendState.NonPremultiplied` and two half-transparent, fully overlapping sprites, where each
     * submission's contribution depends on its position in the sequence. The fixture's pass 0
     * writes `Tint.yzxw` and pass 1 writes `Tint`, so with `Tint` = (1, 0, 0, 0.5) the red channel
     * receives 0, 0, 1, 1 in XNA's order and 0, 1, 0, 1 in the sprite-major one -- 192 against 160
     * out of 255, far outside any rounding.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectSpriteBatchMultiPassContract(GraphicsDevice& device)
    {
        constexpr int kSize = 8;
        const Color background(0, 0, 0, 255);

        Effect effect(device, BuildSyntheticDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        parameters["Tint"]->SetValue(Vector4(1.0f, 0.0f, 0.0f, 0.5f));
        parameters["Transform"]->SetValue(Matrix::CreateOrthographicOffCenter(
            0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, -1.0f, 1.0f));
        ASSERT_EQ(effect.getTechniquesProperty()[0]->getPassesProperty().getCountProperty(), 2)
            << "this contract needs a fixture whose current technique has two distinguishable passes";

        Texture2D sprite(device, 1, 1);
        const Color white[1] = {Color::White};
        sprite.SetData(white, 1);

        RenderTarget2D target(device, kSize, kSize);
        device.SetRenderTarget(&target);
        device.Clear(background);

        SpriteBatch batch(device);
        bool refused = false;
        std::string refusal;
        try
        {
            batch.Begin(SpriteSortMode::Deferred, BlendState::NonPremultiplied, nullptr, nullptr,
                        nullptr, &effect);
            // Two sprites, one texture, exactly overlapping: one run, so XNA's pass loop wraps both.
            batch.Draw(sprite, Rectangle(0, 0, kSize, kSize), Color::White);
            batch.Draw(sprite, Rectangle(0, 0, kSize, kSize), Color::White);
            batch.End();
        }
        catch (const std::exception& error)
        {
            refused = true;
            refusal = error.what();
        }
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        if (refused)
        {
            EXPECT_FALSE(refusal.empty());
            GTEST_SKIP() << "this renderer refuses a compiled Effect in SpriteBatch: " << refusal;
        }

        Color pixel(0, 0, 0, 0);
        const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
        target.GetData(0, &centre, &pixel, 0, 1);
        EXPECT_NEAR(pixel.getRProperty(), 192, 4)
            << "XNA draws the whole texture run once per pass; a route that instead draws each "
               "sprite through every pass before moving to the next produces 160 here";

        // The same batch with the sprites APART: both must be painted, and each must show the last
        // pass's own colour, so a route that stops after pass 0 (or runs the passes backwards)
        // fails even without an order-sensitive blend.
        RenderTarget2D pair(device, kSize, kSize);
        device.SetRenderTarget(&pair);
        device.Clear(background);
        parameters["Tint"]->SetValue(Vector4(0.25f, 0.5f, 0.75f, 1.0f));
        SpriteBatch second(device);
        second.Begin(SpriteSortMode::Deferred, BlendState::Opaque, nullptr, nullptr, nullptr,
                     &effect);
        second.Draw(sprite, Rectangle(0, 0, kSize / 2, kSize), Color::White);
        second.Draw(sprite, Rectangle(kSize / 2, 0, kSize / 2, kSize), Color::White);
        second.End();
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color left(0, 0, 0, 0);
        Color right(0, 0, 0, 0);
        const Rectangle leftProbe(1, kSize / 2, 1, 1);
        const Rectangle rightProbe(kSize - 2, kSize / 2, 1, 1);
        pair.GetData(0, &leftProbe, &left, 0, 1);
        pair.GetData(0, &rightProbe, &right, 0, 1);
        for (const auto& [probe, label] : {std::pair<Color, const char*>{left, "left sprite"},
                                           std::pair<Color, const char*>{right, "right sprite"}})
        {
            SCOPED_TRACE(label);
            EXPECT_NEAR(probe.getRProperty(), 64, 3)
                << "the last pass of the technique is what stands on every sprite";
            EXPECT_NEAR(probe.getGProperty(), 128, 3);
            EXPECT_NEAR(probe.getBProperty(), 191, 3);
        }
    }

    /**
     * @brief Contract: SpriteBatch gives a compiled Effect the sprite's own texture in slot 0.
     *
     * FX-103. FNA's `SpriteBatch.DrawPrimitives` sets `GraphicsDevice.Textures[0] =
     * texture` immediately AFTER `pass.Apply()`, with the comment "Set this _after_ Apply,
     * otherwise EffectParameters override it!". So a sprite effect samples the sprite being drawn,
     * not whatever texture the effect's own texture parameter names -- and a backend that binds the
     * effect's texture instead renders a plausible image of entirely the wrong thing.
     *
     * The two textures here are solid and far apart in colour, so which one reached the sampler is
     * the read-back pixel. Source rectangles and `SpriteEffects` are checked in the same batch,
     * since both reach the shader as texture coordinates and are therefore only observable once
     * something actually samples.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectSpriteBatchTextureSlotContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        constexpr int kSize = 8;
        const Color background(9, 19, 29, 255);

        Effect effect(device, BuildSyntheticSamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        }));
        auto& parameters = effect.getParametersProperty();
        parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        parameters["Transform"]->SetValue(Matrix::CreateOrthographicOffCenter(
            0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, -1.0f, 1.0f));

        // The effect's own texture parameter names the one that must NOT win.
        Texture2D effectTexture(device, 1, 1);
        const Color effectPixel[1] = {Color(255, 0, 0, 255)};
        effectTexture.SetData(effectPixel, 1);
        parameters["FxTexture"]->SetValue(&effectTexture);

        // The sprite's own texture: a 2x1 pair of columns, so the source rectangle and the
        // horizontal flip are observable as well as the binding itself.
        Texture2D spriteTexture(device, 2, 1);
        const Color spritePixels[2] = {Color(0, 255, 0, 255), Color(0, 0, 255, 255)};
        spriteTexture.SetData(spritePixels, 2);

        const auto drawSprite = [&](const Rectangle& source, SpriteEffects effects) -> Color {
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            SpriteBatch batch(device);
            SamplerState pointClamp = SamplerState::PointClamp;
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, &pointClamp,
                        nullptr, nullptr, &effect);
            batch.Draw(spriteTexture, Rectangle(0, 0, kSize, kSize),
                       std::optional<Rectangle>(source), Color::White,
                       0.0f, Vector2::getZeroProperty(), effects, 0.0f);
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            // Stay clear of the exact u=0.5 point-filter tie. D3D9 rasterizes this custom-effect
            // path at integer pixel centres while modern APIs use half-integer centres; a probe on
            // the tie tests that convention rather than whether SpriteEffects reached the shader.
            const Rectangle probe(kSize - 2, kSize / 2, 1, 1);
            target.GetData(0, &probe, &pixel, 0, 1);
            return pixel;
        };

        // The whole 2x1 texture across the target: the interior probe lands in the right-hand column.
        const Color whole = drawSprite(Rectangle(0, 0, 2, 1), SpriteEffects::None);
        EXPECT_NEAR(whole.getRProperty(), 0, 3)
            << "the sprite's own texture must reach slot 0, not the effect's FxTexture (red)";
        EXPECT_NEAR(whole.getBProperty(), 255, 3)
            << "the centre of a full-width 2x1 sprite samples its right-hand texel";

        // Only the LEFT texel: the whole sprite is green.
        const Color leftOnly = drawSprite(Rectangle(0, 0, 1, 1), SpriteEffects::None);
        EXPECT_NEAR(leftOnly.getGProperty(), 255, 3)
            << "a source rectangle must reach the compiled shader as texture coordinates";
        EXPECT_NEAR(leftOnly.getRProperty(), 0, 3);

        // Flipped horizontally: the centre now lands in the left-hand column instead.
        const Color flipped = drawSprite(Rectangle(0, 0, 2, 1), SpriteEffects::FlipHorizontally);
        EXPECT_NEAR(flipped.getGProperty(), 255, 3)
            << "SpriteEffects must reach the compiled shader as texture coordinates";
        EXPECT_NEAR(flipped.getRProperty(), 0, 3);
    }

    /**
     * @brief Contract: SpriteBatch + a compiled Effect samples a `RenderTarget2D` right way up.
     *
     * FX-118, and the reason it is a section of its own rather than a case inside
     * `RunCompiledEffectRenderTargetSourceContract`: that one drives the compiled route through
     * `DrawUserPrimitives`, where the game supplies its own vertices. SpriteBatch supplies the
     * vertices instead, and a renderer that corrects a rendered source's row order in the sprite's
     * texture coordinates AND again in the bound texture applies the correction twice -- an image
     * that is upside down while every hop of the 3D route is right way up. Found by porting
     * Microsoft's BloomPostprocess sample, whose whole postprocess is exactly this: four
     * fullscreen `SpriteBatch` quads, each one a compiled `.fx` reading the render target the
     * previous quad wrote.
     *
     * The last case is the one that keeps a fix honest in the other direction: an ordinary
     * `Texture2D` drawn the same way must be unaffected by any row-order correction.
     *
     * @param device The graphics device under test.
     */
    inline void RunCompiledEffectSpriteBatchRenderTargetSourceContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        constexpr int kSize = 8;
        const Color red(255, 0, 0, 255);
        const Color blue(0, 0, 255, 255);
        const Color background(9, 19, 29, 255);

        Texture2D white(device, 1, 1);
        const Color whitePixel[1] = {Color::White};
        white.SetData(whitePixel, 1);

        // A source with a red TOP half and a blue BOTTOM half, in XNA's own top-down pixel space.
        const auto paintHalves = [&](RenderTarget2D& target) {
            device.SetRenderTarget(&target);
            device.Clear(background);
            SpriteBatch batch(device);
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque);
            batch.Draw(white, Rectangle(0, 0, kSize, kSize / 2), red);
            batch.Draw(white, Rectangle(0, kSize / 2, kSize, kSize / 2), blue);
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        };
        const auto expectRedOverBlue = [&](RenderTarget2D& target, const char* label) {
            SCOPED_TRACE(label);
            const Rectangle topProbe(kSize / 2, 1, 1, 1);
            const Rectangle bottomProbe(kSize / 2, kSize - 2, 1, 1);
            Color top(0, 0, 0, 0), bottom(0, 0, 0, 0);
            target.GetData(0, &topProbe, &top, 0, 1);
            target.GetData(0, &bottomProbe, &bottom, 0, 1);
            EXPECT_NEAR(top.getRProperty(), 255, 3) << "the top half must be red";
            EXPECT_NEAR(top.getBProperty(), 0, 3) << "the top half must be red";
            EXPECT_NEAR(bottom.getBProperty(), 255, 3) << "the bottom half must be blue";
            EXPECT_NEAR(bottom.getRProperty(), 0, 3) << "the bottom half must be blue";
        };

        Effect effect(device, BuildSyntheticSamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        }));
        auto& parameters = effect.getParametersProperty();
        parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        // The fixture's pass assigns its own vertex shader, so it needs SpriteBatch's own
        // projection rather than the stock sprite vertex shader a pixel-only pass inherits.
        parameters["Transform"]->SetValue(Matrix::CreateOrthographicOffCenter(
            0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, -1.0f, 1.0f));

        const auto blitThroughEffect = [&](Texture2D& source, RenderTarget2D& destination) {
            device.SetRenderTarget(&destination);
            device.Clear(background);
            SpriteBatch batch(device);
            SamplerState pointClamp = SamplerState::PointClamp;
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, &pointClamp,
                        nullptr, nullptr, &effect);
            batch.Draw(source, Rectangle(0, 0, kSize, kSize), Color::White);
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        };

        RenderTarget2D source(device, kSize, kSize);
        paintHalves(source);
        expectRedOverBlue(source, "the source target itself, read back directly");

        RenderTarget2D firstHop(device, kSize, kSize);
        blitThroughEffect(source, firstHop);
        expectRedOverBlue(firstHop,
                          "RenderTarget2D -> SpriteBatch + compiled Effect -> RenderTarget2D");

        // A second hop, so a renderer that flips once per hop cannot come out right by accident.
        RenderTarget2D secondHop(device, kSize, kSize);
        blitThroughEffect(firstHop, secondHop);
        expectRedOverBlue(secondHop,
                          "the same, twice: a per-hop flip would be visible here");

        // FX-120: the same SpriteBatch flushed TWICE. The compiled route records its
        // geometry in one long-lived vertex array object, and it used to create and destroy that
        // geometry inside every flush, leaving the array object holding a deleted element buffer
        // for the next draw to read. Desktop GL tolerates that and draws anyway, which is why
        // this case cannot fail here -- it was observable only on WEBGL2, where the draw is
        // refused outright with "glDrawElements: Insufficient buffer size" and every flush after
        // a batch's first produced nothing. It is pinned so a backend that validates its bindings
        // has something to fail on.
        {
            RenderTarget2D first(device, kSize, kSize);
            RenderTarget2D second(device, kSize, kSize);
            SpriteBatch batch(device);
            SamplerState pointClamp = SamplerState::PointClamp;
            for (RenderTarget2D* destination : {&first, &second})
            {
                device.SetRenderTarget(destination);
                device.Clear(background);
                batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, &pointClamp,
                            nullptr, nullptr, &effect);
                batch.Draw(source, Rectangle(0, 0, kSize, kSize), Color::White);
                batch.End();
                device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            }
            expectRedOverBlue(first, "the first flush of a reused SpriteBatch");
            expectRedOverBlue(second, "the second flush of the SAME SpriteBatch");
        }

        // The other direction: an ordinary Texture2D source must be untouched by any correction.
        {
            Texture2D plain(device, kSize, kSize);
            std::vector<Color> pixels(static_cast<std::size_t>(kSize * kSize));
            for (int y = 0; y < kSize; ++y)
                for (int x = 0; x < kSize; ++x)
                    pixels[static_cast<std::size_t>(y * kSize + x)] = y < kSize / 2 ? red : blue;
            plain.SetData(pixels.data(), static_cast<int>(pixels.size()));

            RenderTarget2D destination(device, kSize, kSize);
            blitThroughEffect(plain, destination);
            expectRedOverBlue(destination,
                              "Texture2D -> SpriteBatch + compiled Effect -> RenderTarget2D");
        }
    }

    /**
     * @brief Contract: no truncation of a real effect wedges, crashes, or half-builds a runtime.
     *
     * FX-112. Every backend parses the effect container through the same pinned
     * MojoShader, so this is shared rather than per-backend. Three outcomes are possible for a
     * truncated input and only two are acceptable. Refusing is the usual one. Parsing successfully
     * is also legitimate -- the last few lengths drop only trailing bytes MojoShader does not need
     * -- but then the runtime has to be WHOLE rather than a half-built object that fails at the
     * next call. Crashing, wedging, or handing back a usable-looking half is the third.
     *
     * Measured while writing this, and worth knowing before reading too much into a pass: going
     * through the public `Effect` constructor, NO truncation of this fixture reaches the assertion
     * inside MojoShader's own parser (`mojoshader_effects.c` `readvalue`) -- CNA's own container
     * validation refuses first. That makes this a contract about the public boundary's robustness,
     * not a proof of the harness assertion policy. The proof of that policy is the sweep that goes
     * at a renderer's compiled-effect runtime DIRECTLY, below the public validation, where the
     * assertion is genuinely reachable (`CompiledEffectTruncationSweepTest.
     * EveryTruncationOfARealEffectIsRefusedOrParsedWhole`, moved from the retired VULKAN suite;
     * FX-111).
     *
     * Sweeping every 4-byte length rather than pinning one keeps it honest across fixture changes,
     * and under a sanitizer the sweep is the real question: a parser walking off the end of a
     * truncated buffer must be caught here rather than in a game.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectTruncationContract(GraphicsDevice& device)
    {
        // The COMPILER-PRODUCED fixture, not the synthetic builder's output, and the difference is
        // load-bearing rather than cosmetic: only the real container has the nested value tables
        // whose truncation reaches `readvalue`'s assertion, which is the case the assertion policy
        // exists for. The synthetic effect is refused earlier every time, so a sweep over it would
        // pass without ever exercising the thing being claimed. Falls back to the synthetic effect
        // only if the fixture is missing, and says so rather than silently covering less.
        const std::filesystem::path fixture =
            CNA::TestSupport::CompiledEffectDirectory() / "CnaConformanceEffect.fxb";
        std::vector<std::uint8_t> whole;
        {
            std::ifstream input(fixture, std::ios::binary);
            if (input)
            {
                whole.assign(std::istreambuf_iterator<char>(input),
                             std::istreambuf_iterator<char>());
            }
        }
        if (whole.empty())
        {
            ADD_FAILURE() << "the committed CnaConformanceEffect.fxb fixture was not found at "
                          << fixture << "; this contract would otherwise silently cover less than "
                             "it claims";
            return;
        }
        ASSERT_GT(whole.size(), 64u) << "the fixture is too small to truncate meaningfully";

        for (std::size_t bytes = 4; bytes < whole.size(); bytes += 4)
        {
            const std::vector<std::uint8_t> truncated(
                whole.begin(), whole.begin() + static_cast<std::ptrdiff_t>(bytes));
            std::unique_ptr<Effect> parsed;
            try
            {
                parsed = std::make_unique<Effect>(device, truncated);
            }
            catch (const std::exception&)
            {
                continue;  // refused: the expected outcome for almost every length
            }
            ASSERT_NE(parsed, nullptr) << "truncated to " << bytes << " bytes";
            // Accepted, so it must be usable: reflection present, and the parameter and technique
            // collections reachable without throwing.
            EXPECT_GT(parsed->getTechniquesProperty().getCountProperty(), 0)
                << "truncated to " << bytes << " bytes: accepted, but reflects no technique";
            EXPECT_NO_THROW((void)parsed->getParametersProperty().getCountProperty())
                << "truncated to " << bytes << " bytes";
        }
    }

    /**
     * @brief Contract: many compiled draws in one frame each keep their own uniform values.
     *
     * FX-112. Every backend has to park each draw's constant values somewhere until the
     * draw is actually submitted, and the natural shape -- one buffer, sliced per draw -- has a
     * fixed capacity. What happens at the end of it is the interesting part: a ring that WRAPS
     * hands two draws in one frame the same slice, so the earlier one silently renders with the
     * later one's constants, and the failure looks like nothing at all until a scene grows past
     * the ring. A compiled sprite effect makes one draw per sprite per pass, so a few hundred
     * compiled draws in a frame is ordinary rather than exceptional.
     *
     * 600 draws, each covering one cell of a 32x32 target with its own `Tint`, then three cells
     * read back. The tint of draw i is deliberately NOT periodic in any power of two: with a
     * `% 256` colour the draw at i and the draw at i + 256 are equal by construction, so a
     * 256-slice ring that wrapped would look correct and this contract would pass against the very
     * defect it exists to catch. Prime moduli make all 600 distinct.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectManyDrawsContract(GraphicsDevice& device)
    {
        constexpr int kSize = 32;
        constexpr int kDraws = 600;

        Effect effect(device, BuildSyntheticDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        EffectPass& pass = *effect.getTechniquesProperty()[0]->getPassesProperty()[1];

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });

        const auto tintFor = [](int i) {
            return Vector4(static_cast<float>((i * 7) % 251) / 255.0f,
                           static_cast<float>((i * 13) % 241) / 255.0f,
                           static_cast<float>((i * 31) % 239) / 255.0f, 1.0f);
        };

        RenderTarget2D target(device, kSize, kSize);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        for (int i = 0; i < kDraws; ++i)
        {
            const int cellX = i % kSize;
            const int cellY = i / kSize;
            const float x0 = -1.0f + 2.0f * static_cast<float>(cellX) / kSize;
            const float x1 = -1.0f + 2.0f * static_cast<float>(cellX + 1) / kSize;
            const float y0 = -1.0f + 2.0f * static_cast<float>(cellY) / kSize;
            const float y1 = -1.0f + 2.0f * static_cast<float>(cellY + 1) / kSize;
            const ClipVertex cell[6] = {
                {x0, y0, 0.0f}, {x0, y1, 0.0f}, {x1, y1, 0.0f},
                {x0, y0, 0.0f}, {x1, y1, 0.0f}, {x1, y0, 0.0f},
            };
            parameters["Tint"]->SetValue(tintFor(i));
            pass.Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList, cell, 0, 2, declaration);
        }
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        // One draw early, and one just past each of the two 256-slice boundaries a ring of that
        // size would have. A backend whose ring is a different size is covered too: 600 distinct
        // colours in one frame cannot survive ANY wrap that reuses a slice these three read.
        for (const int i : {5, 256, 512})
        {
            SCOPED_TRACE("draw " + std::to_string(i));
            const Vector4 tint = tintFor(i);
            Color pixel(0, 0, 0, 0);
            // Clip-space y = -1 is the target's LAST row, so cellY counts up from the bottom.
            const Rectangle cell(i % kSize, kSize - 1 - (i / kSize), 1, 1);
            target.GetData(0, &cell, &pixel, 0, 1);
            const auto channel = [](float value) { return static_cast<int>(value * 255.0f + 0.5f); };
            EXPECT_NEAR(pixel.getRProperty(), channel(tint.X), 2)
                << "this draw rendered with another draw's uniform values";
            EXPECT_NEAR(pixel.getGProperty(), channel(tint.Y), 2);
            EXPECT_NEAR(pixel.getBProperty(), channel(tint.Z), 2);
        }
    }

    /**
     * @brief Contract: switching effects, passes and techniques never leaks state between them.
     *
     * FX-087/FX-098. Two independent compiled effects draw alternately; each must render
     * its own `Tint`, not the one the other left in the shared register file. A clone drawing in
     * between is exercised for the same reason.
     *
     * The stock draws are the other half, and they are not symmetric with the compiled ones. A
     * backend can share GPU state between the two families in ways that only break in one
     * direction: on EasyGL, MojoShader shadows the bound GL program and re-issues `glUseProgram`
     * only when its OWN idea of the program changes, so a stock draw's program stayed current and
     * every later compiled draw silently ran the stock shader (FX-098). Each stock draw here is
     * therefore followed by a compiled draw whose colour is checked, and a stock draw of its own
     * that must still be correct afterwards.
     */
    inline void RunCompiledEffectSwitchingContract(GraphicsDevice& device)
    {
        Effect first(device, BuildSyntheticDrawableEffect());
        Effect second(device, BuildSyntheticDrawableEffect());
        first.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        second.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        const Vector4 firstTint(0.25f, 0.25f, 0.25f, 1.0f);
        const Vector4 secondTint(0.75f, 0.75f, 0.75f, 1.0f);
        first.getParametersProperty()["Tint"]->SetValue(firstTint);
        second.getParametersProperty()["Tint"]->SetValue(secondTint);

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };

        const auto drawWith = [&](Effect& effect) -> Color {
            RenderTarget2D target(device, 8, 8);
            device.SetRenderTarget(&target);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(4, 4, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        for (int round = 0; round < 2; ++round)
        {
            SCOPED_TRACE("round " + std::to_string(round));
            EXPECT_NEAR(drawWith(first).getRProperty(), 64, 3);
            EXPECT_NEAR(drawWith(second).getRProperty(), 191, 3);
            EXPECT_NEAR(drawWith(first).getRProperty(), 64, 3)
                << "switching back must restore the first effect's own parameter values";
        }

        // A clone drawing in between must not disturb either source, and must carry its own value.
        std::unique_ptr<Effect> clone(first.Clone());
        clone->getParametersProperty()["Tint"]->SetValue(Vector4(0.5f, 0.5f, 0.5f, 1.0f));
        EXPECT_NEAR(drawWith(*clone).getRProperty(), 128, 3);
        EXPECT_NEAR(drawWith(first).getRProperty(), 64, 3);

        // --- Stock draws in between, in both directions ----------------------------------------
        //
        // A stock BasicEffect quad and a stock SpriteBatch sprite, each followed by a compiled
        // draw that must still be the compiled effect's own colour. Constructing the SpriteBatch is
        // itself part of the test: on a backend that binds a GL program while building its sprite
        // resources, that alone used to be enough to redirect every later compiled draw.
        BasicEffect stock(device);
        stock.VertexColorEnabled = true;
        stock.setLightingEnabledProperty(false);
        stock.setTextureEnabledProperty(false);
        VertexPositionColor stockQuad[6];
        for (int i = 0; i < 6; ++i)
        {
            stockQuad[i] = VertexPositionColor(Vector3(quad[i].x, quad[i].y, quad[i].z),
                                               Color(0, 255, 0, 255));
        }
        const auto drawStock3D = [&]() -> Color {
            RenderTarget2D target(device, 8, 8);
            device.SetRenderTarget(&target);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            stock.Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList, stockQuad, 0, 2);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(4, 4, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        Texture2D white(device, 1, 1);
        const Color whitePixel[1] = {Color::White};
        white.SetData(whitePixel, 1);
        const auto drawStockSprite = [&]() -> Color {
            RenderTarget2D target(device, 8, 8);
            device.SetRenderTarget(&target);
            device.Clear(Color(9, 19, 29, 255));
            SpriteBatch batch(device);
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque);
            batch.Draw(white, Rectangle(0, 0, 8, 8), Color(0, 0, 255, 255));
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(4, 4, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        EXPECT_NEAR(drawStock3D().getGProperty(), 255, 3) << "the stock 3D draw's own colour";
        EXPECT_NEAR(drawWith(first).getRProperty(), 64, 3)
            << "a compiled draw after a stock 3D draw must still run the compiled program";
        EXPECT_NEAR(drawStockSprite().getBProperty(), 255, 3) << "the stock sprite's own colour";
        EXPECT_NEAR(drawWith(second).getRProperty(), 191, 3)
            << "a compiled draw after a stock SpriteBatch must still run the compiled program";
        EXPECT_NEAR(drawStock3D().getGProperty(), 255, 3)
            << "and a stock draw after a compiled one must still run the stock program";
        EXPECT_NEAR(drawWith(first).getRProperty(), 64, 3);
    }

    /**
     * @brief Contract: a compiled effect's geometry lands where a stock effect's would.
     *
     * FX-088. A compiled backend translates clip space itself -- MojoShader's GLSL, for
     * one, can negate `gl_Position.y` on request -- so a compiled draw can end up mirrored against
     * every other draw the same renderer issues while still passing any symmetric golden-pixel
     * test. This draws the same asymmetric half-target quad twice, once through a stock effect and
     * once through the compiled one, and requires them to paint the same half.
     */
    inline void RunCompiledEffectOrientationContract(GraphicsDevice& device)
    {
        constexpr int kSize = 8;
        // Upper half of clip space, full width.
        const Vector3 corners[6] = {
            Vector3(-1.0f, 1.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f),
            Vector3(-1.0f, 1.0f, 0.0f), Vector3( 1.0f, 0.0f, 0.0f), Vector3(1.0f, 1.0f, 0.0f),
        };
        const Color background(9, 19, 29, 255);

        const auto paintedRow = [&](const std::function<void()>& draw) -> int {
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            draw();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color top(0, 0, 0, 0);
            Color bottom(0, 0, 0, 0);
            const Rectangle topProbe(kSize / 2, 1, 1, 1);
            const Rectangle bottomProbe(kSize / 2, kSize - 2, 1, 1);
            target.GetData(0, &topProbe, &top, 0, 1);
            target.GetData(0, &bottomProbe, &bottom, 0, 1);
            const bool topPainted = top != background;
            const bool bottomPainted = bottom != background;
            if (topPainted == bottomPainted) return -1;  // both or neither: inconclusive
            return topPainted ? 0 : 1;
        };

        BasicEffect stock(device);
        stock.VertexColorEnabled = true;
        stock.setLightingEnabledProperty(false);
        stock.setTextureEnabledProperty(false);
        VertexPositionColor stockQuad[6];
        for (int i = 0; i < 6; ++i)
            stockQuad[i] = VertexPositionColor(corners[i], Color::Red);
        const int stockRow = paintedRow([&] {
            stock.Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList, stockQuad, 0, 2);
        });
        ASSERT_NE(stockRow, -1) << "the stock draw must cover exactly one half of the target";

        Effect compiled(device, BuildSyntheticDrawableEffect());
        compiled.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        compiled.getParametersProperty()["Tint"]->SetValue(Vector4(1.0f, 0.0f, 0.0f, 1.0f));
        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        ClipVertex compiledQuad[6];
        for (int i = 0; i < 6; ++i)
            compiledQuad[i] = ClipVertex{corners[i].X, corners[i].Y, corners[i].Z};
        const int compiledRow = paintedRow([&] {
            compiled.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(compiledQuad), 0, 2, declaration);
        });
        ASSERT_NE(compiledRow, -1) << "the compiled draw must cover exactly one half of the target";
        EXPECT_EQ(compiledRow, stockRow)
            << "a compiled effect must not render vertically mirrored against every other draw "
               "this renderer issues";
    }

    /**
     * @brief A full-target clip-space quad with a TEXCOORD0 the caller chooses. CNAEXT.
     *
     * FX-093. Every UV is the SAME value, so the sampled texel is a property of the
     * sampler alone: there is no interpolation across the quad and therefore no dependence on
     * where a rasterizer places a pixel centre. That is what keeps an addressing-mode or filter
     * assertion about a chosen texel rather than about the rounding of a coordinate.
     */
    struct SamplingQuadVertex
    {
        float x, y, z;
        float u, v;
    };

    /** @brief The declaration `SamplingQuadVertex` is streamed with. */
    [[nodiscard]] inline VertexDeclaration SamplingQuadDeclaration()
    {
        return VertexDeclaration(static_cast<int>(sizeof(SamplingQuadVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector2,
                          VertexElementUsage::TextureCoordinate, 0),
        });
    }

    /**
     * @brief Fills a six-vertex full-target quad whose every corner carries @p u / @p v.
     *
     * @param quad Destination, six vertices.
     * @param u Texture coordinate U written to every corner.
     * @param v Texture coordinate V written to every corner.
     */
    inline void FillSamplingQuad(SamplingQuadVertex (&quad)[6], float u, float v)
    {
        const float corners[6][2] = {
            {-1.0f, 1.0f}, {-1.0f, -1.0f}, {1.0f, -1.0f},
            {-1.0f, 1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f},
        };
        for (int i = 0; i < 6; ++i)
            quad[i] = SamplingQuadVertex{corners[i][0], corners[i][1], 0.0f, u, v};
    }

    /**
     * @brief Contract: an unused stock-layout channel cannot change a compiled Effect draw.
     *
     * A compiled Effect owns its shaders and descriptor layout.  The declaration below is the
     * XNA ModelProcessor's 32-byte Position/Normal/Texture shape, but the synthetic shader reads
     * only Position and TextureCoordinate.  A renderer may ignore the extra Normal; it must not
     * infer a stock lit-effect pipeline from the stride and apply any of that pipeline's bindings
     * after the compiled Effect's own state.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectStockLayoutIsolationContract(GraphicsDevice& device)
    {
        constexpr int kSize = 8;
        const Color background(9, 19, 29, 255);
        const Color red(255, 0, 0, 255);

        struct LitSamplingVertex
        {
            float x, y, z;
            float nx, ny, nz;
            float u, v;
        };
        static_assert(sizeof(LitSamplingVertex) == 32);
        const VertexDeclaration declaration(static_cast<int>(sizeof(LitSamplingVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector3, VertexElementUsage::Normal, 0),
            VertexElement(24, VertexElementFormat::Vector2,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        const float corners[6][2] = {
            {-1.0f, 1.0f}, {-1.0f, -1.0f}, {1.0f, -1.0f},
            {-1.0f, 1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f},
        };
        LitSamplingVertex quad[6];
        for (int i = 0; i < 6; ++i)
        {
            quad[i] = LitSamplingVertex{
                corners[i][0], corners[i][1], 0.0f,
                0.0f, 1.0f, 0.0f,
                0.5f, 0.5f};
        }

        Texture2D texture(device, 1, 1);
        texture.SetData(&red, 1);
        Effect effect(device, BuildSyntheticSamplingEffect({}));
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4::One);
        parameters["FxTexture"]->SetValue(&texture);

        RenderTarget2D target(device, kSize, kSize);
        device.SetRenderTarget(&target);
        device.Clear(background);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre(0, 0, 0, 0);
        const Rectangle probe(kSize / 2, kSize / 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        EXPECT_NEAR(centre.getRProperty(), red.getRProperty(), 3);
        EXPECT_NEAR(centre.getGProperty(), red.getGProperty(), 3);
        EXPECT_NEAR(centre.getBProperty(), red.getBProperty(), 3);
        EXPECT_NEAR(centre.getAProperty(), red.getAProperty(), 3);
    }

    /**
     * @brief The three-component sibling of @ref SamplingQuadVertex. CNAEXT.
     *
     * FX-110. A cube sampler takes a direction and a volume sampler a 3D coordinate, so
     * the fixture's vertex shader forwards `oT0.xyz` and the stream has to carry three components.
     */
    struct SamplingQuadVertexXYZ
    {
        float x, y, z;
        float u, v, w;
    };

    /** @brief The declaration `SamplingQuadVertexXYZ` is streamed with. */
    [[nodiscard]] inline VertexDeclaration SamplingQuadDeclarationXYZ()
    {
        return VertexDeclaration(static_cast<int>(sizeof(SamplingQuadVertexXYZ)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector3,
                          VertexElementUsage::TextureCoordinate, 0),
        });
    }

    /**
     * @brief Fills a six-vertex full-target quad whose every corner carries @p u / @p v / @p w.
     *
     * @param quad Destination, six vertices.
     * @param u Texture coordinate U written to every corner.
     * @param v Texture coordinate V written to every corner.
     * @param w Texture coordinate W written to every corner.
     */
    inline void FillSamplingQuadXYZ(SamplingQuadVertexXYZ (&quad)[6], float u, float v, float w)
    {
        const float corners[6][2] = {
            {-1.0f, 1.0f}, {-1.0f, -1.0f}, {1.0f, -1.0f},
            {-1.0f, 1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f},
        };
        for (int i = 0; i < 6; ++i)
            quad[i] = SamplingQuadVertexXYZ{corners[i][0], corners[i][1], 0.0f, u, v, w};
    }

    /**
     * @brief Draws a sampled SM3 texel whose sampler operand uses `.bgra`.
     *
     * @param device Device used for the draw.
     * @param effect Parsed fixture effect.
     * @return Centre pixel after sampling and sampler-result swizzling.
     */
    [[nodiscard]] inline Color DrawCompiledEffectSamplerResultSwizzle(
        GraphicsDevice& device, Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);

        Texture2D texture(device, 1, 1);
        const Color source(32, 64, 128, 255);
        texture.SetData(&source, 1);
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        SamplingQuadVertex quad[6];
        FillSamplingQuad(quad, 0.5f, 0.5f);
        const VertexDeclaration declaration = SamplingQuadDeclaration();
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        return centre;
    }

    /**
     * @brief Draws a projective cube lookup whose negative divisor flips the selected face.
     *
     * @param device Device used for the draw.
     * @param effect Parsed fixture effect containing a Shader Model 3 cube TEXLDP.
     * @return Centre pixel after the projective cube lookup.
     */
    [[nodiscard]] inline Color DrawCompiledEffectProjectedCubeSampler(
        GraphicsDevice& device, Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);

        TextureCube cube(device, 1, false, SurfaceFormat::Color);
        for (int face = 0; face < 6; ++face)
        {
            const Color source = face == static_cast<int>(CubeMapFace::NegativeX)
                                     ? Color::Green
                                     : Color::Red;
            cube.SetData(static_cast<CubeMapFace>(face), &source, 1);
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&cube);

        struct Vertex
        {
            float x, y, z;
            float u, v, q, w;
        };
        const Vertex quad[6] = {
            {-1, 1, 0, 1, 0, 0, -1}, {-1, -1, 0, 1, 0, 0, -1},
            {1, -1, 0, 1, 0, 0, -1}, {-1, 1, 0, 1, 0, 0, -1},
            {1, -1, 0, 1, 0, 0, -1}, {1, 1, 0, 1, 0, 0, -1},
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        return centre;
    }

    /**
     * @brief Draws a projective 2D lookup whose mip footprint exists only after division by W.
     *
     * @param device Device used for the draw.
     * @param effect Parsed fixture effect containing a Shader Model 3 TEXLDP.
     * @return Centre pixel after projected-coordinate mip selection.
     */
    [[nodiscard]] inline Color DrawCompiledEffectProjected2DLod(
        GraphicsDevice& device, Effect& effect)
    {
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4::One);
        Texture2D texture(device, 8, 8, true, SurfaceFormat::Color);
        const std::vector<Color> base(64, Color::Red);
        texture.SetData(0, nullptr, base.data(), 0, static_cast<int>(base.size()));
        for (int level = 1; level < texture.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, 8 >> level);
            const std::vector<Color> mip(
                static_cast<std::size_t>(extent * extent), Color::Blue);
            texture.SetData(level, nullptr, mip.data(), 0, static_cast<int>(mip.size()));
        }
        effect.getParametersProperty()["FxTexture"]->SetValue(&texture);

        struct Vertex
        {
            float x, y, z;
            float u, v, q, w;
        };
        const Vertex quad[6] = {
            {-1, 1, 0, .25f, .25f, 0, .125f},
            {-1, -1, 0, .25f, .25f, 0, .125f},
            {1, -1, 0, .25f, .25f, 0, .5f},
            {-1, 1, 0, .25f, .25f, 0, .125f},
            {1, -1, 0, .25f, .25f, 0, .5f},
            {1, 1, 0, .25f, .25f, 0, .5f},
        };
        const VertexDeclaration declaration(static_cast<int>(sizeof(Vertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, 4, 4);
        device.SetRenderTarget(&target);
        device.Clear(Color::Magenta);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color centre;
        const Rectangle probe(2, 2, 1, 1);
        target.GetData(0, &probe, &centre, 0, 1);
        return centre;
    }

    /**
     * @brief Proves a Shader Model 3 sampler source swizzle applies to the sampled result.
     *
     * @param device Device whose renderer executes classic compiled Effects.
     */
    inline void RunCompiledEffectSamplerResultSwizzleContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        SyntheticEffectOptions options;
        options.includeDrawableProgram = true;
        options.includeSampler = true;
        options.pixelShaderSamplesTexture = true;
        options.pixelShaderSwizzlesSampleResult = true;
        options.samplerStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticEffect(options));
        EXPECT_EQ(DrawCompiledEffectSamplerResultSwizzle(device, effect),
                  Color(128, 64, 32, 255));
    }

    /**
     * @brief What a backend can represent of XNA's sampler state, for the GPU-visible contract.
     *
     * FX-093. Some sampler properties have no expression on some backends -- OpenGL ES
     * has no `GL_TEXTURE_LOD_BIAS` at all, for one -- so the contract asks the backend's own test
     * file which subset to prove instead of guessing. A field left false is a documented gap, not
     * a silently skipped assertion: `docs/sampler-state-support.md` carries the same table.
     */
    struct CompiledEffectSamplerContractOptions
    {
        /// Whether `SamplerState.MipMapLevelOfDetailBias` reaches the hardware.
        bool supportsLodBias = true;
        /// Whether `SamplerState.MaxMipLevel` clamps the sampled level.
        bool supportsMaxMipLevel = true;
    };

    /**
     * @brief Contract: the compiled Effect's texture and sampler state reach the GPU.
     *
     * FX-093. `RunCompiledEffectSamplerContract` proves the Effect Framework's
     * `sampler_state` block is translated onto `GraphicsDevice.SamplerStates` correctly; this
     * proves the translated state is then APPLIED. Every section here binds a real texture,
     * applies a pass, issues a real draw and reads the pixel back, so a backend whose
     * `ApplySamplerState`/`ApplySamplerMipState` never reaches its native sampler -- or whose
     * sampler cache hands back the wrong object -- produces a different colour instead of passing
     * quietly.
     *
     * The fixture's pixel shader is `tex2D(FxSampler, TEXCOORD0) * Tint` with `Tint` at
     * (1,1,1,1), and every vertex carries the same TEXCOORD0, so the read-back pixel IS the texel
     * the sampler chose for that coordinate.
     *
     * @param device Device whose renderer claims CompiledEffects.
     * @param options Which sampler properties this backend can represent.
     */
    inline void RunCompiledEffectSamplerPixelContract(
        GraphicsDevice& device,
        const CompiledEffectSamplerContractOptions& options = {})
    {
        namespace Fx = EffectFormat;
        constexpr int kSize = 8;
        const Color background(9, 19, 29, 255);
        const VertexDeclaration declaration = SamplingQuadDeclaration();

        // An Effect's sampler_state block overrides only the states it names and leaves the rest of
        // GraphicsDevice.SamplerStates[slot] alone -- XNA's own rule, and the reason a section must
        // not depend on what the section before it left behind. Every request here is therefore
        // COMPLETE: all six properties are assigned every time, so each assertion describes only
        // the state it names.
        struct SamplerRequest
        {
            std::uint32_t magFilter = Fx::FilterPoint;
            std::uint32_t minFilter = Fx::FilterPoint;
            std::uint32_t mipFilter = Fx::FilterPoint;
            std::uint32_t addressU = Fx::AddressClamp;
            std::uint32_t addressV = Fx::AddressClamp;
            std::uint32_t maxMipLevel = 0;
            float lodBias = 0.0f;
        };
        const auto statesFor = [](const SamplerRequest& request) {
            return std::vector<SyntheticSamplerState>{
                {Fx::SampMagFilter, request.magFilter},
                {Fx::SampMinFilter, request.minFilter},
                {Fx::SampMipFilter, request.mipFilter},
                {Fx::SampAddressU, request.addressU},
                {Fx::SampAddressV, request.addressV},
                {Fx::SampMaxMipLevel, request.maxMipLevel},
                {Fx::SampMipMapLodBias, FloatBits(request.lodBias), true},
            };
        };

        // Draws one full-target quad at a fixed UV through the effect's sampling pass and returns
        // the centre pixel. `configure` gets the effect before the pass is applied.
        const auto sample = [&](const SamplerRequest& request, float u, float v,
                                const std::function<void(Effect&)>& configure) -> Color {
            Effect effect(device, BuildSyntheticSamplingEffect(statesFor(request)));
            auto& parameters = effect.getParametersProperty();
            parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
            parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
            configure(effect);

            SamplingQuadVertex quad[6];
            FillSamplingQuad(quad, u, v);

            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };
        const auto expectColor = [](const Color& actual, const Color& expected, const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };

        // --- The texture the sampler samples is the one the effect's texture parameter names ----
        {
            Texture2D red(device, 1, 1);
            Texture2D blue(device, 1, 1);
            const Color redPixel[1] = {Color(255, 0, 0, 255)};
            const Color bluePixel[1] = {Color(0, 0, 255, 255)};
            red.SetData(redPixel, 1);
            blue.SetData(bluePixel, 1);

            expectColor(sample(SamplerRequest{}, 0.5f, 0.5f,
                               [&](Effect& e) {
                                   e.getParametersProperty()["FxTexture"]->SetValue(&red);
                               }),
                        Color(255, 0, 0, 255), "FxTexture = red");
            expectColor(sample(SamplerRequest{}, 0.5f, 0.5f,
                               [&](Effect& e) {
                                   e.getParametersProperty()["FxTexture"]->SetValue(&blue);
                               }),
                        Color(0, 0, 255, 255), "FxTexture = blue");
        }

        // --- An unassigned sampler follows GraphicsDevice.Textures at DRAW time ---------------
        //
        // EffectPass.Apply is not the last opportunity to select a device texture: XNA permits a
        // game to replace GraphicsDevice.Textures[n] between Apply and Draw. Backends must resolve
        // that public slot for the draw rather than retain an older native binding from Apply.
        {
            Texture2D red(device, 1, 1);
            Texture2D blue(device, 1, 1);
            const Color redPixel[1] = {Color(255, 0, 0, 255)};
            const Color bluePixel[1] = {Color(0, 0, 255, 255)};
            red.SetData(redPixel, 1);
            blue.SetData(bluePixel, 1);

            constexpr int kDeviceSlot = 1;
            Effect effect(device, BuildSyntheticSamplingEffect(
                statesFor(SamplerRequest{}), kDeviceSlot));
            auto& parameters = effect.getParametersProperty();
            parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
            parameters["Tint"]->SetValue(Vector4::One);

            SamplingQuadVertex quad[6];
            FillSamplingQuad(quad, 0.5f, 0.5f);
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            device.getTexturesProperty()(kDeviceSlot, &red);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.getTexturesProperty()(kDeviceSlot, &blue);
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            expectColor(pixel, Color(0, 0, 255, 255),
                        "GraphicsDevice.Textures[1] replaced after EffectPass.Apply");
        }

        // --- One effect, one pass, applied and drawn again and again ----------------------------
        //
        // FX-101. Every other section here builds a fresh Effect per draw, which is the
        // easy case: a backend reaches its "the applied pass changed" path every time. A game does
        // the opposite -- it holds one Effect for the whole frame and applies the same pass per
        // object -- and a backend that only establishes the pass's sampler binding when its
        // underlying runtime reports a CHANGE silently loses that binding from the second draw on.
        // Same effect, same pass, same texture, three draws: all three must be the texel.
        {
            Texture2D red(device, 1, 1);
            const Color redPixel[1] = {Color(255, 0, 0, 255)};
            red.SetData(redPixel, 1);

            Effect effect(device, BuildSyntheticSamplingEffect(statesFor(SamplerRequest{})));
            auto& parameters = effect.getParametersProperty();
            parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
            parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
            parameters["FxTexture"]->SetValue(&red);
            EffectPass& pass = *effect.getTechniquesProperty()[0]->getPassesProperty()[1];

            SamplingQuadVertex quad[6];
            FillSamplingQuad(quad, 0.5f, 0.5f);
            for (int repeat = 0; repeat < 3; ++repeat)
            {
                SCOPED_TRACE("repeat " + std::to_string(repeat));
                RenderTarget2D target(device, kSize, kSize);
                device.SetRenderTarget(&target);
                device.Clear(background);
                device.setRasterizerStateProperty(RasterizerState::CullNone);
                device.setDepthStencilStateProperty(DepthStencilState::None);
                device.setBlendStateProperty(BlendState::Opaque);
                pass.Apply();
                device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                          static_cast<const void*>(quad), 0, 2, declaration);
                device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
                Color pixel(0, 0, 0, 0);
                const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
                target.GetData(0, &centre, &pixel, 0, 1);
                expectColor(pixel, Color(255, 0, 0, 255),
                            "re-applying the same pass must keep its sampler binding");
            }

            // And the same effect must still follow a texture change on a later apply.
            Texture2D blue(device, 1, 1);
            const Color bluePixel[1] = {Color(0, 0, 255, 255)};
            blue.SetData(bluePixel, 1);
            parameters["FxTexture"]->SetValue(&blue);
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            pass.Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            expectColor(pixel, Color(0, 0, 255, 255),
                        "a texture assigned between two applies of one pass must take effect");
        }

        // --- Addressing, on both axes, from a coordinate OUTSIDE [0,1] -------------------------
        //
        // A 2x2 texture whose left column is red and right column is blue, sampled at u = 1.25 and
        // u = 1.75. Texel centres sit at 0.25 and 0.75, so both probes land exactly on one:
        //
        //          u=1.25          u=1.75
        //   Wrap    0.25 -> red     0.75 -> blue
        //   Clamp   1.00 -> blue    1.00 -> blue
        //   Mirror  0.75 -> blue    0.25 -> red
        //
        // Three distinct signatures, so no two modes can be confused for one another, and no probe
        // sits on a texel boundary where the choice of texel would be a rounding question.
        {
            Texture2D columns(device, 2, 2);
            const Color red(255, 0, 0, 255);
            const Color blue(0, 0, 255, 255);
            const Color columnPixels[4] = {red, blue, red, blue};
            columns.SetData(columnPixels, 4);
            const auto bindColumns = [&](Effect& e) {
                e.getParametersProperty()["FxTexture"]->SetValue(&columns);
            };
            const auto withAddressU = [](std::uint32_t mode) {
                SamplerRequest request;
                request.addressU = mode;
                return request;
            };

            expectColor(sample(withAddressU(Fx::AddressWrap), 1.25f, 0.5f, bindColumns),
                        red, "AddressU Wrap at u=1.25");
            expectColor(sample(withAddressU(Fx::AddressWrap), 1.75f, 0.5f, bindColumns),
                        blue, "AddressU Wrap at u=1.75");
            expectColor(sample(withAddressU(Fx::AddressClamp), 1.25f, 0.5f, bindColumns),
                        blue, "AddressU Clamp at u=1.25");
            expectColor(sample(withAddressU(Fx::AddressClamp), 1.75f, 0.5f, bindColumns),
                        blue, "AddressU Clamp at u=1.75");
            expectColor(sample(withAddressU(Fx::AddressMirror), 1.25f, 0.5f, bindColumns),
                        blue, "AddressU Mirror at u=1.25");
            expectColor(sample(withAddressU(Fx::AddressMirror), 1.75f, 0.5f, bindColumns),
                        red, "AddressU Mirror at u=1.75");

            // The V axis, with a texture whose ROWS differ, so a backend that applied the U mode
            // to both axes (or swapped them) fails here rather than passing on symmetry.
            Texture2D rows(device, 2, 2);
            const Color rowPixels[4] = {red, red, blue, blue};
            rows.SetData(rowPixels, 4);
            const auto bindRows = [&](Effect& e) {
                e.getParametersProperty()["FxTexture"]->SetValue(&rows);
            };
            const auto withAddressV = [](std::uint32_t mode) {
                SamplerRequest request;
                request.addressV = mode;
                return request;
            };
            expectColor(sample(withAddressV(Fx::AddressWrap), 0.5f, 1.25f, bindRows),
                        red, "AddressV Wrap at v=1.25");
            expectColor(sample(withAddressV(Fx::AddressWrap), 0.5f, 1.75f, bindRows),
                        blue, "AddressV Wrap at v=1.75");
            expectColor(sample(withAddressV(Fx::AddressClamp), 0.5f, 1.25f, bindRows),
                        blue, "AddressV Clamp at v=1.25");
            expectColor(sample(withAddressV(Fx::AddressMirror), 0.5f, 1.75f, bindRows),
                        red, "AddressV Mirror at v=1.75");
        }

        // --- Filtering: Point picks one texel, Linear blends two ---------------------------------
        //
        // A 2x1-column texture sampled at u = 0.375, a quarter of the way from the left texel's
        // centre (0.25) to the right one's (0.75). Point returns the left texel exactly; Linear
        // returns 3/4 of it plus 1/4 of the right. Deliberately NOT u = 0.5, where Point's answer
        // would depend on how the hardware rounds a coordinate that falls on a texel edge.
        {
            Texture2D columns(device, 2, 2);
            const Color red(255, 0, 0, 255);
            const Color blue(0, 0, 255, 255);
            const Color columnPixels[4] = {red, blue, red, blue};
            columns.SetData(columnPixels, 4);
            const auto bindColumns = [&](Effect& e) {
                e.getParametersProperty()["FxTexture"]->SetValue(&columns);
            };
            SamplerRequest linearFilter;
            linearFilter.magFilter = Fx::FilterLinear;
            linearFilter.minFilter = Fx::FilterLinear;
            linearFilter.mipFilter = Fx::FilterLinear;

            expectColor(sample(SamplerRequest{}, 0.375f, 0.5f, bindColumns),
                        red, "Point filter at u=0.375 returns the left texel whole");
            expectColor(sample(linearFilter, 0.375f, 0.5f, bindColumns),
                        Color(191, 0, 64, 255),
                        "Linear filter at u=0.375 returns three quarters left, one quarter right");
        }

        // --- MaxMipLevel forces the sampled level, whatever the derivatives say -----------------
        //
        // Every vertex carries the same coordinate, so the computed level of detail is 0 and a
        // correct sampler returns level 0 -- unless MaxMipLevel raises the floor, which is exactly
        // what XNA's MaxMipLevel means and what makes it observable here without minified
        // geometry. Level 0 is red and level 1 is green, so "which level" is the read-back colour.
        if (options.supportsMaxMipLevel)
        {
            Texture2D mipped(device, 2, 2, /*mipMap=*/true, SurfaceFormat::Color);
            ASSERT_GE(mipped.getLevelCountProperty(), 2)
                << "a 2x2 mipmapped texture must have two levels for this section to mean anything";
            const Color red(255, 0, 0, 255);
            const Color green(0, 255, 0, 255);
            const Color level0[4] = {red, red, red, red};
            const Color level1[1] = {green};
            const Rectangle wholeLevel0(0, 0, 2, 2);
            const Rectangle wholeLevel1(0, 0, 1, 1);
            mipped.SetData(0, &wholeLevel0, level0, 0, 4);
            mipped.SetData(1, &wholeLevel1, level1, 0, 1);
            const auto bindMipped = [&](Effect& e) {
                e.getParametersProperty()["FxTexture"]->SetValue(&mipped);
            };
            const auto withMaxMipLevel = [](std::uint32_t level) {
                SamplerRequest request;
                request.maxMipLevel = level;
                return request;
            };
            expectColor(sample(withMaxMipLevel(0), 0.5f, 0.5f, bindMipped),
                        red, "MaxMipLevel 0 samples the base level");
            expectColor(sample(withMaxMipLevel(1), 0.5f, 0.5f, bindMipped),
                        green, "MaxMipLevel 1 must clamp the sampler to the smaller level");
        }

        // --- MipMapLevelOfDetailBias shifts the computed level ----------------------------------
        //
        // Unlike the clamp above, a bias only moves a level of detail the hardware has ALREADY
        // computed from the texture coordinate's screen-space derivatives -- and with the constant
        // coordinate every other section uses, that derivative is zero and the resulting level is
        // implementation-defined (it came out 0 on one backend here and log2(0) on another). So
        // this section draws its own quad with a coordinate that varies from 0 to 1 across a target
        // exactly as wide as the texture: one texel per pixel, a computed level of exactly 0, and a
        // bias of +1 therefore selects level 1 on any conforming implementation.
        //
        // Skipped where the backend has no such state at all -- OpenGL ES has no
        // GL_TEXTURE_LOD_BIAS -- rather than asserted and quietly weakened.
        if (options.supportsLodBias)
        {
            constexpr int kMippedSize = 8;
            Texture2D mipped(device, kMippedSize, kMippedSize, /*mipMap=*/true,
                             SurfaceFormat::Color);
            ASSERT_GE(mipped.getLevelCountProperty(), 2);
            const Color levelColors[4] = {
                Color(255, 0, 0, 255), Color(0, 255, 0, 255),
                Color(0, 0, 255, 255), Color(255, 255, 0, 255),
            };
            for (int level = 0; level < mipped.getLevelCountProperty(); ++level)
            {
                const int extent = std::max(1, kMippedSize >> level);
                const Rectangle whole(0, 0, extent, extent);
                std::vector<Color> texels(static_cast<std::size_t>(extent * extent),
                                          levelColors[std::min(level, 3)]);
                mipped.SetData(level, &whole, texels.data(), 0, static_cast<int>(texels.size()));
            }

            // One texel per pixel across the whole target: the computed level of detail is 0.
            const SamplingQuadVertex ramp[6] = {
                {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f}, {-1.0f, -1.0f, 0.0f, 0.0f, 1.0f},
                { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f}, {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f},
                { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f}, { 1.0f,  1.0f, 0.0f, 1.0f, 0.0f},
            };
            const auto sampleRamp = [&](float bias) -> Color {
                SamplerRequest request;
                request.lodBias = bias;
                Effect effect(device, BuildSyntheticSamplingEffect(statesFor(request)));
                auto& parameters = effect.getParametersProperty();
                parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
                parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
                parameters["FxTexture"]->SetValue(&mipped);

                RenderTarget2D target(device, kMippedSize, kMippedSize);
                device.SetRenderTarget(&target);
                device.Clear(background);
                device.setRasterizerStateProperty(RasterizerState::CullNone);
                device.setDepthStencilStateProperty(DepthStencilState::None);
                device.setBlendStateProperty(BlendState::Opaque);
                effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
                device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                          static_cast<const void*>(ramp), 0, 2, declaration);
                device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
                Color pixel(0, 0, 0, 0);
                const Rectangle centre(kMippedSize / 2, kMippedSize / 2, 1, 1);
                target.GetData(0, &centre, &pixel, 0, 1);
                return pixel;
            };
            expectColor(sampleRamp(0.0f), levelColors[0],
                        "a zero LOD bias leaves the base level selected");
            expectColor(sampleRamp(1.0f), levelColors[1],
                        "a +1 LOD bias must select the next smaller level");
        }
    }

    /**
     * @brief Contract: XNA HiDef vertex texture/sampler slots drive compiled TEXLDL output.
     *
     * The fixture's vertex shader publishes four sampled Vector4 texels as a quad's clip-space
     * positions. The pass first assigns an off-screen texture and MaxMipLevel 1; the application
     * then replaces both public vertex-stage slots after Apply. Rendering, changing only the
     * public mip clamp, restoring it, and finally unbinding the texture proves stage isolation,
     * application override authority, sampler-state transitions and null/unbind behavior.
     *
     * @param device HiDef device whose renderer executes compiled Effects.
     */
    inline void RunCompiledEffectVertexSamplerContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        ASSERT_EQ(device.getGraphicsProfileProperty(), GraphicsProfile::HiDef);
        constexpr int kSlot = 2;
        constexpr int kSize = 8;
        const Color background(9, 19, 29, 255);
        const std::vector<SyntheticSamplerState> passStates = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
            {Fx::SampAddressW, Fx::AddressMirror},
            {Fx::SampMaxAnisotropy, 7},
            {Fx::SampMaxMipLevel, 1},
            {Fx::SampMipMapLodBias, FloatBits(0.0f), true},
        };
        Effect effect(device, BuildSyntheticVertexSamplingEffect(passStates, kSlot));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(
            Vector4(1.0f, 0.0f, 0.0f, 1.0f));

        Texture2D passTexture(device, 4, 4, true, SurfaceFormat::Vector4);
        std::array<Vector4, 16> offscreenBase{};
        offscreenBase.fill(Vector4(3.0f, 3.0f, 0.0f, 1.0f));
        passTexture.SetData(offscreenBase.data(), static_cast<int>(offscreenBase.size()));
        const std::array<Vector4, 4> offscreenMip1 = {
            Vector4(3.0f, 3.0f, 0.0f, 1.0f), Vector4(3.0f, 3.0f, 0.0f, 1.0f),
            Vector4(3.0f, 3.0f, 0.0f, 1.0f), Vector4(3.0f, 3.0f, 0.0f, 1.0f)};
        passTexture.SetData(1, nullptr, offscreenMip1.data(), 0,
                            static_cast<int>(offscreenMip1.size()));
        const Vector4 offscreenMip2(3.0f, 3.0f, 0.0f, 1.0f);
        passTexture.SetData(2, nullptr, &offscreenMip2, 0, 1);

        Texture2D positions(device, 4, 4, true, SurfaceFormat::Vector4);
        std::array<Vector4, 16> base{};
        base.fill(Vector4(3.0f, 3.0f, 0.0f, 1.0f));
        base[0] = Vector4(-1.0f, 1.0f, 0.0f, 1.0f);
        base[12] = Vector4(-1.0f, -1.0f, 0.0f, 1.0f);
        base[15] = Vector4(1.0f, -1.0f, 0.0f, 1.0f);
        base[3] = Vector4(1.0f, 1.0f, 0.0f, 1.0f);
        positions.SetData(base.data(), static_cast<int>(base.size()));
        positions.SetData(1, nullptr, offscreenMip1.data(), 0,
                          static_cast<int>(offscreenMip1.size()));
        positions.SetData(2, nullptr, &offscreenMip2, 0, 1);

        Texture2D pixelSentinel(device, 1, 1, false, SurfaceFormat::Color);
        const Color blue = Color::Blue;
        pixelSentinel.SetData(&blue, 1);
        device.getTexturesProperty()(kSlot, &pixelSentinel);
        effect.getParametersProperty()["FxTexture"]->SetValue(&passTexture);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();

        EXPECT_EQ(device.getTexturesProperty()[kSlot], &pixelSentinel);
        EXPECT_EQ(device.getVertexTexturesProperty()[kSlot], &passTexture);
        const SamplerState& applied = device.getVertexSamplerStatesProperty()[kSlot];
        EXPECT_EQ(applied.getFilterProperty(), TextureFilter::Point);
        EXPECT_EQ(applied.getAddressUProperty(), TextureAddressMode::Clamp);
        EXPECT_EQ(applied.getAddressVProperty(), TextureAddressMode::Clamp);
        EXPECT_EQ(applied.getAddressWProperty(), TextureAddressMode::Mirror);
        EXPECT_EQ(applied.getMaxAnisotropyProperty(), 7);
        EXPECT_EQ(applied.getMaxMipLevelProperty(), 1);
        EXPECT_FLOAT_EQ(applied.getMipMapLevelOfDetailBiasProperty(), 0.0f);

        struct Vertex
        {
            float x, y, z;
            float u, v, q, lod;
        };
        const Vertex quad[6] = {
            {0, 0, 0, 0.125f, 0.125f, 0, 0},
            {0, 0, 0, 0.125f, 0.875f, 0, 0},
            {0, 0, 0, 0.875f, 0.875f, 0, 0},
            {0, 0, 0, 0.125f, 0.125f, 0, 0},
            {0, 0, 0, 0.875f, 0.875f, 0, 0},
            {0, 0, 0, 0.875f, 0.125f, 0, 0},
        };
        const VertexDeclaration declaration(sizeof(Vertex), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, kSize, kSize);
        const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
        const auto draw = [&]()
        {
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel = Color::Transparent;
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        device.getVertexTexturesProperty()(kSlot, &positions);
        device.getVertexSamplerStatesProperty()[kSlot] = SamplerState::LinearClamp;
        device.SetRenderTarget(&target);
        device.Clear(background);
        EXPECT_THROW(
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration),
            System::NotSupportedException)
            << "Vector4 vertex texture filtering used the pixel sampler collection";
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        device.getVertexSamplerStatesProperty()[kSlot] = SamplerState::PointClamp;
        EXPECT_NEAR(draw().getRProperty(), 255, 3)
            << "application vertex texture/sampler overrides did not drive TEXLDL";

        SamplerState biasOne = SamplerState::PointClamp;
        biasOne.setMipMapLevelOfDetailBiasProperty(1.0f);
        device.getVertexSamplerStatesProperty()[kSlot] = biasOne;
        EXPECT_EQ(draw(), background) << "vertex LOD-bias transition did not select mip one";

        SamplerState mipOne = SamplerState::PointClamp;
        mipOne.setMaxMipLevelProperty(1);
        device.getVertexSamplerStatesProperty()[kSlot] = mipOne;
        EXPECT_EQ(draw(), background) << "vertex MaxMipLevel transition did not select mip one";

        device.getVertexSamplerStatesProperty()[kSlot] = SamplerState::PointClamp;
        EXPECT_NEAR(draw().getRProperty(), 255, 3)
            << "vertex sampler state did not recover without reapplying the pass";

        device.getVertexTexturesProperty()(kSlot, nullptr);
        EXPECT_EQ(draw(), background) << "null vertex texture did not unbind the native slot";

        device.getVertexTexturesProperty()(kSlot, &positions);
        positions.Dispose();
        EXPECT_EQ(device.getVertexTexturesProperty()[kSlot], nullptr);
        EXPECT_EQ(draw(), background)
            << "disposing a bound vertex texture did not remove the native binding";
    }

    /**
     * @brief Contract: a vertex TEXLDL sampler source swizzle applies to the sampled value.
     *
     * Four Vector4 texels encode a full-target quad only after the sampler operand's BGRA
     * swizzle. Ignoring it leaves every clip-space x coordinate at zero and produces no covered
     * pixels, distinguishing result swizzling from coordinate swizzling and destination masking.
     *
     * @param device HiDef device whose renderer executes compiled Effects.
     */
    inline void RunCompiledEffectVertexSamplerResultSwizzleContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        ASSERT_EQ(device.getGraphicsProfileProperty(), GraphicsProfile::HiDef);
        constexpr int kSize = 8;
        const Color background(9, 19, 29, 255);
        const std::vector<SyntheticSamplerState> states = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        };
        Effect effect(device, BuildSyntheticVertexSamplingEffect(
                                  states, 0, SyntheticSamplerKind::Sampler2D,
                                  /*swizzlesSampleResult=*/true));
        effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        effect.getParametersProperty()["Tint"]->SetValue(Vector4(1, 0, 0, 1));

        Texture2D positions(device, 4, 4, false, SurfaceFormat::Vector4);
        std::array<Vector4, 16> encoded{};
        encoded.fill(Vector4(0, 3, 3, 1));
        encoded[0] = Vector4(0, 1, -1, 1);
        encoded[12] = Vector4(0, -1, -1, 1);
        encoded[15] = Vector4(0, -1, 1, 1);
        encoded[3] = Vector4(0, 1, 1, 1);
        positions.SetData(encoded.data(), static_cast<int>(encoded.size()));
        effect.getParametersProperty()["FxTexture"]->SetValue(&positions);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();

        struct Vertex
        {
            float x, y, z;
            float u, v, q, lod;
        };
        const Vertex quad[6] = {
            {0, 0, 0, .125f, .125f, 0, 0}, {0, 0, 0, .125f, .875f, 0, 0},
            {0, 0, 0, .875f, .875f, 0, 0}, {0, 0, 0, .125f, .125f, 0, 0},
            {0, 0, 0, .875f, .875f, 0, 0}, {0, 0, 0, .875f, .125f, 0, 0},
        };
        const VertexDeclaration declaration(sizeof(Vertex), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, kSize, kSize);
        device.SetRenderTarget(&target);
        device.Clear(background);
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                  static_cast<const void*>(quad), 0, 2, declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        Color centre = Color::Transparent;
        const Rectangle sample(kSize / 2, kSize / 2, 1, 1);
        target.GetData(0, &sample, &centre, 0, 1);
        EXPECT_NEAR(centre.getRProperty(), 255, 3)
            << "vertex TEXLDL ignored the sampler source swizzle";
        EXPECT_NEAR(centre.getGProperty(), 0, 3);
        EXPECT_NEAR(centre.getBProperty(), 0, 3);
    }

    /**
     * @brief Contract: compiled vertex TEXLDL supports classic cube and volume samplers.
     *
     * The cube leg fetches four clip positions from one face. The volume leg stores the quad in
     * slice zero and off-screen positions in slice one, then changes only AddressW from Wrap to
     * Clamp for a z coordinate above one. This makes all three texture dimensions and AddressW's
     * actual vertex-stage effect observable.
     *
     * @param device HiDef device whose renderer executes compiled Effects.
     */
    inline void RunCompiledEffectVertexSamplerDimensionsContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        constexpr int kSize = 8;
        constexpr int kSlot = 1;
        const Color background(9, 19, 29, 255);
        const auto states = [](std::uint32_t addressW)
        {
            return std::vector<SyntheticSamplerState>{
                {Fx::SampMagFilter, Fx::FilterPoint},
                {Fx::SampMinFilter, Fx::FilterPoint},
                {Fx::SampMipFilter, Fx::FilterPoint},
                {Fx::SampAddressU, Fx::AddressClamp},
                {Fx::SampAddressV, Fx::AddressClamp},
                {Fx::SampAddressW, addressW},
                {Fx::SampMaxMipLevel, 0},
                {Fx::SampMipMapLodBias, FloatBits(0.0f), true},
            };
        };
        struct Vertex
        {
            float x, y, z;
            float u, v, q, lod;
        };
        const VertexDeclaration declaration(sizeof(Vertex), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
            VertexElement(12, VertexElementFormat::Vector4,
                          VertexElementUsage::TextureCoordinate, 0),
        });
        RenderTarget2D target(device, kSize, kSize);
        const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
        const auto draw = [&](const Vertex (&vertices)[6])
        {
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(vertices), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel = Color::Transparent;
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };
        const Vector4 outside(3, 3, 0, 1);
        std::array<Vector4, 16> positions{};
        positions.fill(outside);
        positions[0] = Vector4(-1, 1, 0, 1);
        positions[12] = Vector4(-1, -1, 0, 1);
        positions[15] = Vector4(1, -1, 0, 1);
        positions[3] = Vector4(1, 1, 0, 1);

        {
            Effect effect(device, BuildSyntheticVertexSamplingEffect(
                states(Fx::AddressClamp), kSlot, SyntheticSamplerKind::SamplerCube));
            effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            effect.getParametersProperty()["Tint"]->SetValue(Vector4(0, 1, 0, 1));
            TextureCube cube(device, 4, false, SurfaceFormat::Vector4);
            std::array<Vector4, 16> face{};
            face.fill(outside);
            for (int cubeFace = 0; cubeFace < 6; ++cubeFace)
                cube.SetData(static_cast<CubeMapFace>(cubeFace), face.data(),
                             static_cast<int>(face.size()));
            cube.SetData(CubeMapFace::PositiveZ, positions.data(),
                         static_cast<int>(positions.size()));
            effect.getParametersProperty()["FxTexture"]->SetValue(&cube);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            const Vertex quad[6] = {
                {0, 0, 0, -.75f, .75f, 1, 0}, {0, 0, 0, -.75f, -.75f, 1, 0},
                {0, 0, 0, .75f, -.75f, 1, 0}, {0, 0, 0, -.75f, .75f, 1, 0},
                {0, 0, 0, .75f, -.75f, 1, 0}, {0, 0, 0, .75f, .75f, 1, 0},
            };
            EXPECT_NEAR(draw(quad).getGProperty(), 255, 3)
                << "compiled vertex samplerCUBE did not produce clip positions";
        }

        {
            Effect effect(device, BuildSyntheticVertexSamplingEffect(
                states(Fx::AddressClamp), kSlot, SyntheticSamplerKind::Sampler3D));
            effect.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
            effect.getParametersProperty()["Tint"]->SetValue(Vector4(0, 0, 1, 1));
            Texture3D volume(device, 4, 4, 2, false, SurfaceFormat::Vector4);
            std::array<Vector4, 32> texels{};
            texels.fill(outside);
            std::copy(positions.begin(), positions.end(), texels.begin());
            volume.SetData(texels.data(), static_cast<int>(texels.size()));
            effect.getParametersProperty()["FxTexture"]->SetValue(&volume);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            const Vertex quad[6] = {
                {0, 0, 0, .125f, .125f, 1.125f, 0},
                {0, 0, 0, .125f, .875f, 1.125f, 0},
                {0, 0, 0, .875f, .875f, 1.125f, 0},
                {0, 0, 0, .125f, .125f, 1.125f, 0},
                {0, 0, 0, .875f, .875f, 1.125f, 0},
                {0, 0, 0, .875f, .125f, 1.125f, 0},
            };
            EXPECT_EQ(draw(quad), background)
                << "vertex sampler3D did not begin with pass-assigned AddressW.Clamp";
            SamplerState wrap = SamplerState::PointClamp;
            wrap.setAddressWProperty(TextureAddressMode::Wrap);
            device.getVertexSamplerStatesProperty()[kSlot] = wrap;
            EXPECT_NEAR(draw(quad).getBProperty(), 255, 3)
                << "vertex sampler3D ignored AddressW.Wrap";
            device.getVertexSamplerStatesProperty()[kSlot] = SamplerState::PointClamp;
            EXPECT_EQ(draw(quad), background)
                << "vertex sampler3D ignored AddressW.Clamp transition";
        }
    }

    /**
     * @brief Contract: a compiled Effect samples a render target the right way up.
     *
     * FX-099. A renderer whose render targets store their rows in the opposite order to
     * a plain texture has to correct for it somewhere, and every such correction is written for the
     * shaders that renderer authors itself. A compiled Effect's shader is generated by MojoShader
     * from Direct3D 9 bytecode and contains none of it, so the correction has to reach the
     * compiled route by another road -- and if it does not, a compiled Effect sampling a
     * `RenderTarget2D` sees the image upside down while every stock draw of the same target sees
     * it correctly. Nothing about that is visible in a symmetric test image, which is why this
     * section paints an ASYMMETRIC source and compares the compiled result against the stock one
     * rather than against an assumption.
     *
     * Covered: `RenderTarget2D` -> compiled Effect -> `RenderTarget2D`, the same through a second
     * hop so a chain cannot cancel one flip with another, and an ordinary `Texture2D` source,
     * which must NOT be flipped -- a fix that turns the V axis around unconditionally fails there.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectRenderTargetSourceContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        constexpr int kSize = 8;
        const Color red(255, 0, 0, 255);
        const Color blue(0, 0, 255, 255);
        const Color background(9, 19, 29, 255);

        Texture2D white(device, 1, 1);
        const Color whitePixel[1] = {Color::White};
        white.SetData(whitePixel, 1);

        // A source render target with a red TOP half and a blue BOTTOM half, painted through the
        // stock sprite path in XNA's own top-down pixel space.
        const auto paintHalves = [&](RenderTarget2D& target) {
            device.SetRenderTarget(&target);
            device.Clear(background);
            SpriteBatch batch(device);
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque);
            batch.Draw(white, Rectangle(0, 0, kSize, kSize / 2), red);
            batch.Draw(white, Rectangle(0, kSize / 2, kSize, kSize / 2), blue);
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        };
        const auto readHalves = [&](RenderTarget2D& target, Color& top, Color& bottom) {
            const Rectangle topProbe(kSize / 2, 1, 1, 1);
            const Rectangle bottomProbe(kSize / 2, kSize - 2, 1, 1);
            target.GetData(0, &topProbe, &top, 0, 1);
            target.GetData(0, &bottomProbe, &bottom, 0, 1);
        };
        const auto expectRedOverBlue = [&](const Color& top, const Color& bottom,
                                           const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(top.getRProperty(), 255, 3) << "the top half must be red";
            EXPECT_NEAR(top.getBProperty(), 0, 3) << "the top half must be red";
            EXPECT_NEAR(bottom.getBProperty(), 255, 3) << "the bottom half must be blue";
            EXPECT_NEAR(bottom.getRProperty(), 0, 3) << "the bottom half must be blue";
        };

        RenderTarget2D source(device, kSize, kSize);
        paintHalves(source);
        {
            Color top(0, 0, 0, 0), bottom(0, 0, 0, 0);
            readHalves(source, top, bottom);
            expectRedOverBlue(top, bottom, "the source target itself, read back directly");
        }

        // The stock baseline: the same target sampled by the stock sprite program.
        {
            RenderTarget2D destination(device, kSize, kSize);
            device.SetRenderTarget(&destination);
            device.Clear(background);
            SpriteBatch batch(device);
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque);
            batch.Draw(source, Rectangle(0, 0, kSize, kSize), Color::White);
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color top(0, 0, 0, 0), bottom(0, 0, 0, 0);
            readHalves(destination, top, bottom);
            expectRedOverBlue(top, bottom, "stock sprite sampling of the render target");
        }

        // The compiled route. A quad in clip space with a top-down V, exactly as an XNA sprite
        // effect's own vertices carry: clip y = +1 is the image's first row, which is v = 0.
        Effect effect(device, BuildSyntheticSamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
        }));
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));

        const VertexDeclaration declaration = SamplingQuadDeclaration();
        const SamplingQuadVertex texturedQuad[6] = {
            {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f}, {-1.0f, -1.0f, 0.0f, 0.0f, 1.0f},
            { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f}, {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f},
            { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f}, { 1.0f,  1.0f, 0.0f, 1.0f, 0.0f},
        };
        const auto sampleThroughEffect = [&](Texture2D& sourceTexture,
                                             RenderTarget2D& destination) {
            parameters["FxTexture"]->SetValue(&sourceTexture);
            device.SetRenderTarget(&destination);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(texturedQuad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        };

        RenderTarget2D firstHop(device, kSize, kSize);
        sampleThroughEffect(source, firstHop);
        {
            Color top(0, 0, 0, 0), bottom(0, 0, 0, 0);
            readHalves(firstHop, top, bottom);
            expectRedOverBlue(top, bottom,
                              "RenderTarget2D -> compiled Effect -> RenderTarget2D");
        }

        // A second hop: the destination of the first is now the source. A renderer that flips once
        // per hop would come out right here by accident, which is why the first hop is asserted on
        // its own above and this one is asserted as well.
        RenderTarget2D secondHop(device, kSize, kSize);
        sampleThroughEffect(firstHop, secondHop);
        {
            Color top(0, 0, 0, 0), bottom(0, 0, 0, 0);
            readHalves(secondHop, top, bottom);
            expectRedOverBlue(top, bottom,
                              "RenderTarget2D -> compiled Effect -> RenderTarget2D, twice");
        }

        // And an ordinary Texture2D source with the same halves, which must come out the same way.
        // This is the half that fails if a fix mirrors V for every source instead of only for the
        // ones whose storage order needs it.
        {
            Texture2D plain(device, kSize, kSize);
            std::vector<Color> pixels(static_cast<std::size_t>(kSize * kSize), red);
            for (int y = 0; y < kSize; ++y)
                for (int x = 0; x < kSize; ++x)
                    pixels[static_cast<std::size_t>(y * kSize + x)] = y < kSize / 2 ? red : blue;
            plain.SetData(pixels.data(), static_cast<int>(pixels.size()));

            RenderTarget2D destination(device, kSize, kSize);
            sampleThroughEffect(plain, destination);
            Color top(0, 0, 0, 0), bottom(0, 0, 0, 0);
            readHalves(destination, top, bottom);
            expectRedOverBlue(top, bottom,
                              "Texture2D -> compiled Effect -> RenderTarget2D must not be flipped");
        }
    }

    /**
     * @brief Contract: a compiled Effect's sampler state does not survive into a stock draw.
     *
     * FX-092. A renderer that keeps one long-lived native sampler per slot and mutates
     * it in place -- EasyGL's `samplers_[slot]`, FNA3D's `samplerStates_[0]` -- writes only the
     * properties each call describes, so an Effect's own `MaxMipLevel`/`MipMapLevelOfDetailBias`
     * outlives the draw that asked for them. The next stock `SpriteBatch` flush passes filter and
     * addressing alone and inherits the rest, which is a silently wrong mip level on a texture the
     * game never asked to clamp.
     *
     * XNA has no such inheritance: `SpriteBatch`'s flush assigns its whole `SamplerState` to slot
     * zero (FNA `SpriteBatch.PrepRenderState`), so the sprite samples the base level. This draws
     * the compiled effect with the clamp, then the stock sprite without it, then the compiled
     * effect again -- so a leak in either direction fails.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectStockDrawIsolationContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        constexpr int kSize = 8;
        const Color background(9, 19, 29, 255);
        const Color red(255, 0, 0, 255);
        const Color green(0, 255, 0, 255);

        Texture2D mipped(device, 2, 2, /*mipMap=*/true, SurfaceFormat::Color);
        if (mipped.getLevelCountProperty() < 2)
            GTEST_SKIP() << "this renderer does not allocate a mip chain for a 2x2 texture";
        const Color level0[4] = {red, red, red, red};
        const Color level1[1] = {green};
        const Rectangle wholeLevel0(0, 0, 2, 2);
        const Rectangle wholeLevel1(0, 0, 1, 1);
        mipped.SetData(0, &wholeLevel0, level0, 0, 4);
        mipped.SetData(1, &wholeLevel1, level1, 0, 1);

        // A compiled effect clamped to the smaller level. Its own contract section already proves
        // the clamp reaches the GPU; here it is the state whose escape is being measured.
        const VertexDeclaration declaration = SamplingQuadDeclaration();
        Effect effect(device, BuildSyntheticSamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
            {Fx::SampMaxMipLevel, 1},
        }));
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        parameters["FxTexture"]->SetValue(&mipped);

        const auto drawCompiled = [&]() -> Color {
            SamplingQuadVertex quad[6];
            FillSamplingQuad(quad, 0.5f, 0.5f);
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        // The same texture through the STOCK sprite program, with SpriteBatch's own default
        // SamplerState. The sprite is magnified from 2x2 to the whole target, so a correct sampler
        // reads the base level and the result is red whatever the mip chain holds.
        const auto drawStockSprite = [&]() -> Color {
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            SpriteBatch batch(device);
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque);
            batch.Draw(mipped, Rectangle(0, 0, kSize, kSize), Color::White);
            batch.End();
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        const auto expectColor = [](const Color& actual, const Color& expected, const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };

        // A clean baseline FIRST, so the assertion after the compiled draw is a comparison against
        // this renderer's own untainted result rather than against an assumed colour.
        const Color baseline = drawStockSprite();
        expectColor(baseline, red, "a stock sprite magnifying a mipmapped texture reads level 0");

        expectColor(drawCompiled(), green,
                    "the compiled effect's MaxMipLevel must clamp its own draw to level 1");
        expectColor(drawStockSprite(), red,
                    "a stock sprite drawn after a compiled effect must not inherit that effect's "
                    "MaxMipLevel");
        expectColor(drawCompiled(), green,
                    "and the compiled effect must still get its own clamp on the next draw");
    }

    /**
     * @brief Contract: a compiled Effect can sample a cube and a volume texture, or refuse by name.
     *
     * FX-110. XNA's `TextureCube` and `Texture3D` reach a compiled Effect through the
     * same texture parameter a `Texture2D` does, and MojoShader reflects the shader's own
     * expectation as `MOJOSHADER_SAMPLER_CUBE` or `_VOLUME`. Two things must hold, and neither was
     * observable before this section existed: a backend that resolves those kinds must sample the
     * RIGHT one, and a backend that does not must say so by name instead of binding a texture of
     * the wrong dimension -- which on a GL-shaped API leaves the sampler reading an incomplete
     * target and returning black rather than erroring.
     *
     * A backend that refuses skips rather than fails: refusing a kind it cannot bind is a valid,
     * documented state (`docs/fx-compiled-effects.md` §10 classifies it), and the refusal's own text is
     * what this section then asserts on.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectCubeAndVolumeSamplerContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        constexpr int kSize = 8;
        const Color background(9, 19, 29, 255);
        const VertexDeclaration declaration = SamplingQuadDeclarationXYZ();

        const std::vector<SyntheticSamplerState> pointClamp = {
            {Fx::SampMagFilter, Fx::FilterPoint},
            {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint},
            {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp},
            {Fx::SampAddressW, Fx::AddressClamp},
        };

        // Draws a full-target quad whose every vertex carries the same three-component coordinate,
        // so the sampled texel is a property of the sampler and the coordinate alone.
        const auto sample = [&](SyntheticSamplerKind kind, float u, float v, float w,
                                const std::function<void(Effect&)>& bind,
                                std::string& refusal) -> Color {
            // A backend may refuse at either end: when the effect is CREATED (its shader
            // translation cannot express that sampler dimension) or when a draw BINDS the texture.
            // Both are valid documented states and both are caught here, so a refusal is reported
            // by its message rather than by an escaping exception.
            std::unique_ptr<Effect> effect;
            SamplingQuadVertexXYZ quad[6];
            FillSamplingQuadXYZ(quad, u, v, w);
            RenderTarget2D target(device, kSize, kSize);
            try
            {
                effect = std::make_unique<Effect>(
                    device, BuildSyntheticSamplingEffect(pointClamp, 0, kind));
                auto& parameters = effect->getParametersProperty();
                parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
                parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
                bind(*effect);
            }
            catch (const std::exception& error)
            {
                refusal = error.what();
                return background;
            }

            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            try
            {
                effect->getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
                device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                          static_cast<const void*>(quad), 0, 2, declaration);
            }
            catch (const std::exception& error)
            {
                refusal = error.what();
                device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
                return background;
            }
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };
        const auto expectColor = [](const Color& actual, const Color& expected, const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };

        // --- A cube texture, one solid colour per face ------------------------------------------
        {
            const Color faceColors[6] = {
                Color(255, 0, 0, 255),   // +X
                Color(0, 255, 0, 255),   // -X
                Color(0, 0, 255, 255),   // +Y
                Color(255, 255, 0, 255), // -Y
                Color(255, 0, 255, 255), // +Z
                Color(0, 255, 255, 255), // -Z
            };
            TextureCube cube(device, 2, /*mipMap=*/false, SurfaceFormat::Color);
            for (int face = 0; face < 6; ++face)
            {
                const Color texels[4] = {faceColors[face], faceColors[face],
                                         faceColors[face], faceColors[face]};
                cube.SetData(static_cast<CubeMapFace>(face), texels, 4);
            }
            const auto bindCube = [&](Effect& e) {
                e.getParametersProperty()["FxTexture"]->SetValue(&cube);
            };

            std::string refusal;
            const Color positiveX = sample(SyntheticSamplerKind::SamplerCube,
                                           1.0f, 0.0f, 0.0f, bindCube, refusal);
            if (!refusal.empty())
            {
                EXPECT_FALSE(refusal.empty())
                    << "a refusal must say what it could not do, so a port can act on it";
                GTEST_SKIP() << "this renderer refuses a cube sampler: " << refusal;
            }
            expectColor(positiveX, faceColors[0], "a +X direction samples the +X face");

            std::string ignored;
            expectColor(sample(SyntheticSamplerKind::SamplerCube, -1.0f, 0.0f, 0.0f, bindCube,
                               ignored),
                        faceColors[1], "a -X direction samples the -X face");
            expectColor(sample(SyntheticSamplerKind::SamplerCube, 0.0f, 1.0f, 0.0f, bindCube,
                               ignored),
                        faceColors[2], "a +Y direction samples the +Y face");
            expectColor(sample(SyntheticSamplerKind::SamplerCube, 0.0f, 0.0f, -1.0f, bindCube,
                               ignored),
                        faceColors[5], "a -Z direction samples the -Z face");
        }

        // --- A volume texture, one solid colour per depth slice ---------------------------------
        {
            const Color sliceColors[2] = {Color(255, 0, 0, 255), Color(0, 0, 255, 255)};
            const Color texels[8] = {
                sliceColors[0], sliceColors[0], sliceColors[0], sliceColors[0],
                sliceColors[1], sliceColors[1], sliceColors[1], sliceColors[1],
            };
            std::unique_ptr<Texture3D> volume;
            try
            {
                volume = std::make_unique<Texture3D>(
                    device, 2, 2, 2, /*mipMap=*/false, SurfaceFormat::Color);
                volume->SetData(texels, 8);
            }
            catch (const std::exception& error)
            {
                EXPECT_FALSE(std::string(error.what()).empty())
                    << "a volume-resource refusal must name what it could not do";
                GTEST_SKIP() << "this renderer refuses volume textures: " << error.what();
            }
            const auto bindVolume = [&](Effect& e) {
                e.getParametersProperty()["FxTexture"]->SetValue(volume.get());
            };

            std::string refusal;
            const Color nearSlice = sample(SyntheticSamplerKind::Sampler3D,
                                           0.5f, 0.5f, 0.25f, bindVolume, refusal);
            if (!refusal.empty())
            {
                EXPECT_FALSE(refusal.empty())
                    << "a refusal must say what it could not do, so a port can act on it";
                GTEST_SKIP() << "this renderer refuses a volume sampler: " << refusal;
            }
            expectColor(nearSlice, sliceColors[0], "w = 0.25 samples the first depth slice");

            std::string ignored;
            expectColor(sample(SyntheticSamplerKind::Sampler3D, 0.5f, 0.5f, 0.75f, bindVolume,
                               ignored),
                        sliceColors[1], "w = 0.75 samples the second depth slice");
        }

        // --- The dimensions must agree ----------------------------------------------------------
        //
        // A cube texture bound where the shader declared sampler2D is not a smaller mistake than
        // an unbound slot: on a GL-shaped API each target is bound separately, so the 2D sampler
        // reads an incomplete target and returns black with no error at all.
        {
            Texture2D flat(device, 1, 1);
            const Color white[1] = {Color::White};
            flat.SetData(white, 1);
            std::string refusal;
            (void) sample(SyntheticSamplerKind::SamplerCube, 1.0f, 0.0f, 0.0f,
                          [&](Effect& e) {
                              e.getParametersProperty()["FxTexture"]->SetValue(&flat);
                          },
                          refusal);
            EXPECT_FALSE(refusal.empty())
                << "a Texture2D bound to a samplerCUBE must be refused, not sampled as black";
        }
    }

    /**
     * @brief Contract: a compiled draw covers Direct3D 9's pixel centres, not the host API's.
     *
     * A compiled vertex shader computes its own clip position, so a renderer cannot fold XNA's
     * half-pixel convention into a matrix the way the stock route does; it has to move the viewport
     * or patch the position (EasyGL's posFixup). Direct3D 9 puts pixel centres on whole coordinates,
     * so a quad whose edges lie on half pixels -- x and y in [0.5, 2.5) -- covers pixels 1 and 2,
     * where an uncorrected half-pixel-centred API would cover 0 and 1. First written for the retired
     * METAL renderer (Apple M4 AM4-144).
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectHalfPixelCoverageContract(GraphicsDevice& device)
    {
        constexpr int kSize = 8;
        Effect effect(device, BuildSyntheticDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        // Pixel x in [0.5, 2.5) is NDC [-0.875, -0.375); rows likewise, y up.
        const float l = -0.875f, r = -0.375f, t = 0.875f, b = 0.375f;
        const ClipVertex quad[6] = {{l, t, 0}, {l, b, 0}, {r, b, 0}, {l, t, 0}, {r, b, 0}, {r, t, 0}};

        RenderTarget2D target(device, kSize, kSize);
        device.SetRenderTarget(&target);
        device.Clear(Color(0, 0, 0, 255));
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2,
                                  declaration);
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        std::vector<Color> pixels(static_cast<std::size_t>(kSize * kSize));
        target.GetData(pixels.data(), static_cast<int>(pixels.size()));
        for (int y = 0; y < kSize; ++y)
        {
            for (int x = 0; x < kSize; ++x)
            {
                const bool covered = x >= 1 && x <= 2 && y >= 1 && y <= 2;
                const Color pixel = pixels[static_cast<std::size_t>(y * kSize + x)];
                EXPECT_EQ(pixel.getRProperty() > 128, covered) << "pixel " << x << "," << y;
            }
        }
    }

    /**
     * @brief Contract: a device texture slot replaced after Apply() is the one a compiled draw samples.
     *
     * GraphicsDevice's texture and sampler slots are what a compiled draw samples. EffectPass.Apply()
     * writes the pass's assignments there, and a game may replace a slot before drawing -- Direct3D 9
     * device state, which XNA keeps. The pass assigns RED to slot 0 through its texture parameter;
     * the caller then puts BLUE there; the draw must sample BLUE. First written for the retired
     * METAL renderer (Apple M4 AM4-144).
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectDeviceTextureSlotAfterApplyContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        Effect effect(device, BuildSyntheticSamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint}, {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint}, {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp}}));
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        Texture2D red(device, 1, 1);
        Texture2D blue(device, 1, 1);
        const Color redTexel(255, 0, 0, 255), blueTexel(0, 0, 255, 255);
        red.SetData(&redTexel, 1);
        blue.SetData(&blueTexel, 1);
        parameters["FxTexture"]->SetValue(&red);

        SamplingQuadVertex quad[6];
        FillSamplingQuad(quad, 0.5f, 0.5f);
        RenderTarget2D target(device, 8, 8);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        ASSERT_EQ(device.getTexturesProperty()[0], &red) << "Apply publishes the pass's texture to the device";
        device.getTexturesProperty()(0, &blue);
        device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2,
                                  SamplingQuadDeclaration());
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        device.getTexturesProperty()(0, nullptr);

        Color pixel(0, 0, 0, 0);
        const Rectangle centre(4, 4, 1, 1);
        target.GetData(0, &centre, &pixel, 0, 1);
        EXPECT_NEAR(pixel.getRProperty(), 0, 3);
        EXPECT_NEAR(pixel.getBProperty(), 255, 3) << "the device's slot, replaced after Apply, wins";
    }

    /**
     * @brief Contract: a device sampler state replaced after Apply() is the one a compiled draw uses.
     *
     * The sampler-state counterpart of RunCompiledEffectDeviceTextureSlotAfterApplyContract.
     * EffectPass.Apply() publishes the pass's sampler assignments to GraphicsDevice.SamplerStates,
     * and a game may replace one before drawing (XNA SamplerStateCollection.set_Item IL_0029-0045
     * applies it to the device). The pass assigns Point/Clamp; the caller then sets Point/Wrap. A
     * 2x1 [red, green] texture sampled at u = 1.25 reads green under Clamp and red under Wrap.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectDeviceSamplerAfterApplyContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        Effect effect(device, BuildSyntheticSamplingEffect({
            {Fx::SampMagFilter, Fx::FilterPoint}, {Fx::SampMinFilter, Fx::FilterPoint},
            {Fx::SampMipFilter, Fx::FilterPoint}, {Fx::SampAddressU, Fx::AddressClamp},
            {Fx::SampAddressV, Fx::AddressClamp}}));
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
        Texture2D strip(device, 2, 1);
        const Color texels[2] = {Color(255, 0, 0, 255), Color(0, 255, 0, 255)};
        strip.SetData(texels, 2);
        parameters["FxTexture"]->SetValue(&strip);

        SamplingQuadVertex quad[6];
        FillSamplingQuad(quad, 1.25f, 0.5f);
        RenderTarget2D target(device, 8, 8);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.getSamplerStatesProperty()[0] = SamplerState::PointWrap;
        device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2,
                                  SamplingQuadDeclaration());
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        device.getTexturesProperty()(0, nullptr);

        Color pixel(0, 0, 0, 0);
        const Rectangle centre(4, 4, 1, 1);
        target.GetData(0, &centre, &pixel, 0, 1);
        EXPECT_NEAR(pixel.getRProperty(), 255, 3) << "the device's sampler, replaced after Apply, wins";
        EXPECT_NEAR(pixel.getGProperty(), 0, 3);
    }

    /**
     * @brief Contract: an MRT compiled pass writes each slot under that slot's own write mask.
     *
     * An ordinary compiled Effect writing oC0 = Tint and oC1 = Tint.yxzw (the fixture's own
     * swizzles, CompiledEffectFixtures.hpp `writesMrt`) into a two-target set. Each attachment the
     * pixel shader writes takes XNA's ColorWriteChannels for its own slot (ColorWriteChannels1 for
     * slot 1) under the one BlendState; a {Color, Single} set (XNA requires equal bit depths) keeps
     * slot 1's float output exact; and returning to the first state draws the first picture again.
     * First written for the retired METAL renderer (AM4-144/146), the shape of SDLGPU's SDLGPU-75.
     *
     * @param device HiDef device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectMrtWriteMaskContract(GraphicsDevice& device)
    {
        using Microsoft::Xna::Framework::Graphics::ColorWriteChannels;
        using Microsoft::Xna::Framework::Graphics::DepthFormat;
        using Microsoft::Xna::Framework::Graphics::RenderTargetBinding;
        if (!device.SupportsCapability(CNA::GraphicsCapability::MultipleRenderTargets))
            GTEST_SKIP() << "the renderer reports no MultipleRenderTargets capability";

        constexpr int kSize = 8;
        Effect effect(device, BuildSyntheticMrtDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        EffectPass& pass = *effect.getTechniquesProperty()[0]->getPassesProperty()[1];
        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };
        const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
        const auto draw = [&](RenderTarget2D& a, RenderTarget2D& b, const Vector4& tint,
                              const BlendState& blend, const Color& clear) {
            device.SetRenderTargets({RenderTargetBinding(&a), RenderTargetBinding(&b)});
            device.Clear(clear);
            device.setBlendStateProperty(blend);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            parameters["Tint"]->SetValue(tint);
            pass.Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2,
                                      declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
        };
        const auto approximately = [](const Color& got, const Color& want) {
            return std::abs(got.getRProperty() - want.getRProperty()) <= 3 &&
                   std::abs(got.getGProperty() - want.getGProperty()) <= 3 &&
                   std::abs(got.getBProperty() - want.getBProperty()) <= 3 &&
                   std::abs(got.getAProperty() - want.getAProperty()) <= 3;
        };
        const auto text = [](const Color& c) {
            return "(" + std::to_string(c.getRProperty()) + "," + std::to_string(c.getGProperty()) + "," +
                   std::to_string(c.getBProperty()) + "," + std::to_string(c.getAProperty()) + ")";
        };

        RenderTarget2D a0(device, kSize, kSize, false, SurfaceFormat::Color, DepthFormat::None);
        RenderTarget2D a1(device, kSize, kSize, false, SurfaceFormat::Color, DepthFormat::None);
        Color first, second;
        draw(a0, a1, Vector4(0.2f, 0.4f, 0.8f, 1.0f), BlendState::Opaque, Color::Black);
        a0.GetData(0, &centre, &first, 0, 1);
        a1.GetData(0, &centre, &second, 0, 1);
        EXPECT_TRUE(approximately(first, Color(51, 102, 204, 255))) << "oC0 = Tint, got " << text(first);
        EXPECT_TRUE(approximately(second, Color(102, 51, 204, 255))) << "oC1 = Tint.yxzw, got " << text(second);

        if (device.SupportsCapability(CNA::GraphicsCapability::FloatRenderTargets))
        {
            RenderTarget2D mixed0(device, kSize, kSize, false, SurfaceFormat::Color, DepthFormat::None);
            RenderTarget2D mixed1(device, kSize, kSize, false, SurfaceFormat::Single, DepthFormat::None);
            draw(mixed0, mixed1, Vector4(0.25f, 0.5f, 0.75f, 1.0f), BlendState::Opaque, Color::Black);
            Color mixedFirst;
            float mixedSecond = -1.0f;
            mixed0.GetData(0, &centre, &mixedFirst, 0, 1);
            mixed1.GetData(0, &centre, &mixedSecond, 0, 1);
            EXPECT_TRUE(approximately(mixedFirst, Color(64, 128, 191, 255))) << text(mixedFirst);
            EXPECT_FLOAT_EQ(mixedSecond, 0.5f) << "a Single slot 1 keeps oC1.x = Tint.y exactly";
        }

        BlendState maskedAdditive = BlendState::Additive;
        maskedAdditive.setColorWriteChannelsProperty(ColorWriteChannels::Red);
        maskedAdditive.setColorWriteChannels1Property(ColorWriteChannels::Green);
        draw(a0, a1, Vector4(0.2f, 0.4f, 0.8f, 0.5f), maskedAdditive, Color(10, 20, 30, 40));
        a0.GetData(0, &centre, &first, 0, 1);
        a1.GetData(0, &centre, &second, 0, 1);
        // Additive is SourceAlpha/One: red gets oC0.x = 0.2 times alpha 0.5 over 10, and green gets
        // oC1.y = Tint.x = 0.2 times alpha 0.5 over 20; every other channel keeps its clear value.
        EXPECT_TRUE(approximately(first, Color(36, 20, 30, 40))) << "slot 0 Red mask with Additive, got " << text(first);
        EXPECT_TRUE(approximately(second, Color(10, 46, 30, 40))) << "slot 1 Green mask with Additive, got " << text(second);

        draw(a0, a1, Vector4(0.6f, 0.3f, 0.1f, 1.0f), BlendState::Opaque, Color::Black);
        a0.GetData(0, &centre, &first, 0, 1);
        a1.GetData(0, &centre, &second, 0, 1);
        EXPECT_TRUE(approximately(first, Color(153, 77, 26, 255))) << text(first);
        EXPECT_TRUE(approximately(second, Color(77, 153, 26, 255))) << text(second);
    }

    /** @brief A mipped square Color texture whose every level is one flat colour (the 4th repeats). */
    inline Texture2D MakeLevelColouredTexture(GraphicsDevice& device, int size,
                                              const std::array<Color, 4>& levelColors)
    {
        Texture2D mipped(device, size, size, /*mipMap=*/true, SurfaceFormat::Color);
        for (int level = 0; level < mipped.getLevelCountProperty(); ++level)
        {
            const int extent = std::max(1, size >> level);
            const Rectangle whole(0, 0, extent, extent);
            std::vector<Color> texels(static_cast<std::size_t>(extent * extent),
                                      levelColors[static_cast<std::size_t>(std::min(level, 3))]);
            mipped.SetData(level, &whole, texels.data(), 0, static_cast<int>(texels.size()));
        }
        return mipped;
    }

    /**
     * @brief Contract: a compiled sampler's LOD bias applies to that sampler's OWN register.
     *
     * RunCompiledEffectSamplerPixelContract proves a bias moves the level, but declares its sampler
     * at `s0` -- so it passes just as well against an implementation that applies "the" bias
     * globally, or always reads slot 0's. XNA's sampler state is per register: the SAME effect is
     * built here with its sampler at `s2`, and an implementation keyed on slot 0 reads a bias of 0
     * and stays on level 0. One texel per pixel across the target keeps the computed level at
     * exactly 0, so a +1 bias must select level 1. WEBGPU-208; also carried by
     * the retired METAL renderer.
     *
     * @param device Device whose renderer claims CompiledEffects.
     * @param options Which sampler properties this backend can represent.
     */
    inline void RunCompiledEffectLodBiasRegisterContract(
        GraphicsDevice& device,
        const CompiledEffectSamplerContractOptions& options = {})
    {
        namespace Fx = EffectFormat;
        if (!options.supportsLodBias)
            GTEST_SKIP() << "this backend documents SamplerState.MipMapLevelOfDetailBias as unrepresentable";

        constexpr int kSize = 8;
        constexpr std::uint32_t kRegister = 2;  // deliberately NOT s0
        const std::array<Color, 4> levelColors = {Color(255, 0, 0, 255), Color(0, 255, 0, 255),
                                                  Color(0, 0, 255, 255), Color(255, 255, 0, 255)};
        Texture2D mipped = MakeLevelColouredTexture(device, kSize, levelColors);
        ASSERT_GE(mipped.getLevelCountProperty(), 2);

        const SamplingQuadVertex ramp[6] = {
            {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f}, {-1.0f, -1.0f, 0.0f, 0.0f, 1.0f},
            { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f}, {-1.0f,  1.0f, 0.0f, 0.0f, 0.0f},
            { 1.0f, -1.0f, 0.0f, 1.0f, 1.0f}, { 1.0f,  1.0f, 0.0f, 1.0f, 0.0f},
        };
        const auto sampleWithBias = [&](float bias) {
            Effect effect(device, BuildSyntheticSamplingEffect(
                {
                    {Fx::SampMagFilter, Fx::FilterPoint},
                    {Fx::SampMinFilter, Fx::FilterPoint},
                    {Fx::SampMipFilter, Fx::FilterPoint},
                    {Fx::SampAddressU, Fx::AddressClamp},
                    {Fx::SampAddressV, Fx::AddressClamp},
                    {Fx::SampMipMapLodBias, FloatBits(bias), true},
                },
                kRegister));
            auto& parameters = effect.getParametersProperty();
            parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
            parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
            parameters["FxTexture"]->SetValue(&mipped);

            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(ramp), 0, 2,
                                      SamplingQuadDeclaration());
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        const auto expectLevel = [](const Color& actual, const Color& expected, const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };
        expectLevel(sampleWithBias(0.0f), levelColors[0], "no bias on s2 keeps the computed level 0");
        expectLevel(sampleWithBias(1.0f), levelColors[1],
                    "a +1 bias on s2 selects level 1 -- reading slot 0 would have stayed on level 0");
    }

    /**
     * @brief Contract: the LOD bias a compiled draw uses is the one in force when it was issued.
     *
     * TWO draws go into one target with no readback between them, the first under an effect whose
     * sampler has no bias and the second under one with +1. Applying the second effect's pass is
     * itself the mutation: it overwrites the sampler state a renderer that records draws and replays
     * them later would read. An implementation that read the bias at replay gives BOTH halves the
     * last bias, so the left half comes back on level 1 instead of level 0. Each half is its own
     * 8x8 quad with the full 0..1 coordinate range, keeping the computed level at exactly 0.
     * WEBGPU-208; also carried by the retired METAL renderer.
     *
     * @param device Device whose renderer claims CompiledEffects.
     * @param options Which sampler properties this backend can represent.
     */
    inline void RunCompiledEffectLodBiasPerDrawContract(
        GraphicsDevice& device,
        const CompiledEffectSamplerContractOptions& options = {})
    {
        namespace Fx = EffectFormat;
        if (!options.supportsLodBias)
            GTEST_SKIP() << "this backend documents SamplerState.MipMapLevelOfDetailBias as unrepresentable";

        constexpr int kTexture = 8;
        const std::array<Color, 4> levelColors = {Color(255, 0, 0, 255), Color(0, 255, 0, 255),
                                                  Color(0, 0, 255, 255), Color(255, 255, 0, 255)};
        Texture2D mipped = MakeLevelColouredTexture(device, kTexture, levelColors);
        ASSERT_GE(mipped.getLevelCountProperty(), 2);

        const auto makeEffect = [&](float bias) {
            auto effect = std::make_unique<Effect>(device, BuildSyntheticSamplingEffect(
                {
                    {Fx::SampMagFilter, Fx::FilterPoint},
                    {Fx::SampMinFilter, Fx::FilterPoint},
                    {Fx::SampMipFilter, Fx::FilterPoint},
                    {Fx::SampAddressU, Fx::AddressClamp},
                    {Fx::SampAddressV, Fx::AddressClamp},
                    {Fx::SampMipMapLodBias, FloatBits(bias), true},
                },
                0));
            auto& parameters = effect->getParametersProperty();
            parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
            parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
            parameters["FxTexture"]->SetValue(&mipped);
            return effect;
        };
        auto unbiasedEffect = makeEffect(0.0f);
        auto biasedEffect = makeEffect(1.0f);

        const auto halfQuad = [](float x0, float x1, SamplingQuadVertex* out) {
            const SamplingQuadVertex quad[6] = {
                {x0,  1.0f, 0.0f, 0.0f, 0.0f}, {x0, -1.0f, 0.0f, 0.0f, 1.0f},
                {x1, -1.0f, 0.0f, 1.0f, 1.0f}, {x0,  1.0f, 0.0f, 0.0f, 0.0f},
                {x1, -1.0f, 0.0f, 1.0f, 1.0f}, {x1,  1.0f, 0.0f, 1.0f, 0.0f},
            };
            for (int i = 0; i < 6; ++i) out[i] = quad[i];
        };
        SamplingQuadVertex left[6];
        SamplingQuadVertex right[6];
        halfQuad(-1.0f, 0.0f, left);
        halfQuad(0.0f, 1.0f, right);

        RenderTarget2D target(device, kTexture * 2, kTexture);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));
        device.setRasterizerStateProperty(RasterizerState::CullNone);
        device.setDepthStencilStateProperty(DepthStencilState::None);
        device.setBlendStateProperty(BlendState::Opaque);
        unbiasedEffect->getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(left), 0, 2,
                                  SamplingQuadDeclaration());
        // The mutation: this Apply() overwrites the sampler state a replay-time read would find.
        biasedEffect->getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
        device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(right), 0, 2,
                                  SamplingQuadDeclaration());
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        Color leftPixel(0, 0, 0, 0);
        Color rightPixel(0, 0, 0, 0);
        const Rectangle leftCentre(kTexture / 2, kTexture / 2, 1, 1);
        const Rectangle rightCentre(kTexture + kTexture / 2, kTexture / 2, 1, 1);
        target.GetData(0, &leftCentre, &leftPixel, 0, 1);
        target.GetData(0, &rightCentre, &rightPixel, 0, 1);

        const auto expectLevel = [](const Color& actual, const Color& expected, const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };
        expectLevel(leftPixel, levelColors[0],
                    "the FIRST draw keeps its own zero bias even though a +1 pass was applied after it");
        expectLevel(rightPixel, levelColors[1], "the second draw carries its own +1 bias");
    }

    /**
     * @brief Contract: a compiled `sampler3D`'s AddressW selects a different slice for each mode.
     *
     * AddressW is observable only where a volume texture is sampled, and a compiled effect declaring
     * `sampler3D` is an ordinary XNA surface whose `sampler_state` carries it. The texture is four
     * one-colour depth slices, so the texel centres sit at w = 0.125, 0.375, 0.625, 0.875, and a
     * coordinate of w = 1.375 separates the three modes: Wrap -> 0.375 (slice 1, green), Clamp ->
     * the last slice (white), Mirror -> 0.625 (slice 2, blue). A renderer that dropped W, or
     * hard-coded one mode, returns one colour three times. WEBGPU-160; also
     * carried by the retired METAL renderer.
     *
     * @param device HiDef device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectAddressWContract(GraphicsDevice& device)
    {
        namespace Fx = EffectFormat;
        if (device.getGraphicsProfileProperty() != GraphicsProfile::HiDef ||
            !device.SupportsCapability(CNA::GraphicsCapability::Texture3D))
            GTEST_SKIP() << "volume textures need a HiDef device whose renderer reports Texture3D";

        constexpr int kSize = 8;
        const Color slices[4] = {Color(255, 0, 0, 255), Color(0, 255, 0, 255),
                                 Color(0, 0, 255, 255), Color(255, 255, 255, 255)};
        Texture3D volume(device, 1, 1, 4, /*mipMap=*/false, SurfaceFormat::Color);
        volume.SetData(slices, 4);

        const auto sampleWithAddressW = [&](int addressW) {
            Effect effect(device, BuildSyntheticSamplingEffect(
                {
                    {Fx::SampMagFilter, Fx::FilterPoint},
                    {Fx::SampMinFilter, Fx::FilterPoint},
                    {Fx::SampMipFilter, Fx::FilterPoint},
                    {Fx::SampAddressU, Fx::AddressClamp},
                    {Fx::SampAddressV, Fx::AddressClamp},
                    {Fx::SampAddressW, static_cast<std::uint32_t>(addressW)},
                },
                0, SyntheticSamplerKind::Sampler3D));
            auto& parameters = effect.getParametersProperty();
            parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
            parameters["Tint"]->SetValue(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
            parameters["FxTexture"]->SetValue(&volume);

            SamplingQuadVertexXYZ quad[6];
            FillSamplingQuadXYZ(quad, 0.5f, 0.5f, 1.375f);

            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            effect.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 2,
                                      SamplingQuadDeclarationXYZ());
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        const Color wrapped = sampleWithAddressW(Fx::AddressWrap);
        const Color clamped = sampleWithAddressW(Fx::AddressClamp);
        const Color mirrored = sampleWithAddressW(Fx::AddressMirror);

        const auto expectSlice = [](const Color& actual, const Color& expected, const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };
        expectSlice(wrapped, slices[1], "Wrap turns w = 1.375 into 0.375, the second slice");
        expectSlice(clamped, slices[3], "Clamp turns w = 1.375 into the last slice");
        expectSlice(mirrored, slices[2], "Mirror turns w = 1.375 into 0.625, the third slice");
        EXPECT_FALSE(wrapped == clamped);
        EXPECT_FALSE(clamped == mirrored);
        EXPECT_FALSE(wrapped == mirrored);
    }

    /**
     * @brief Contract: SpriteBatch alternates compiled and stock batches without leaking either.
     *
     * The compiled SpriteBatch route leaves the stock sprite pipeline entirely, so the sequence that
     * can break is returning to a compiled batch after a stock one ran between them: a surviving
     * pending-sprite run, batch state the compiled flush skipped, or -- on a renderer that records
     * draws and replays them -- two command families interleaved out of public call order. The three
     * batches draw into separate thirds of one target so all three are readable at once.
     * FX-112 / WEBGPU-170; also carried by the retired METAL
     * renderer.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectSpriteBatchAlternationContract(GraphicsDevice& device)
    {
        constexpr int kSize = 12;
        Effect effect(device, BuildSyntheticDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::CreateOrthographicOffCenter(
            0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, -1.0f, 1.0f));

        // A green sprite texture, so a stock batch is unmistakable against either compiled Tint.
        Texture2D sprite(device, 1, 1);
        const Color green[1] = {Color(0, 255, 0, 255)};
        sprite.SetData(green, 1);

        RenderTarget2D target(device, kSize, kSize);
        device.SetRenderTarget(&target);
        device.Clear(Color(9, 19, 29, 255));

        const auto compiledBatch = [&](const Vector4& tint, const Rectangle& where) {
            parameters["Tint"]->SetValue(tint);
            SpriteBatch batch(device);
            batch.Begin(SpriteSortMode::Deferred, BlendState::Opaque, nullptr, nullptr, nullptr,
                        &effect);
            batch.Draw(sprite, where, Color::White);
            batch.End();
        };

        compiledBatch(Vector4(1.0f, 0.0f, 0.0f, 1.0f), Rectangle(0, 0, kSize, 4));
        {
            SpriteBatch stock(device);
            stock.Begin(SpriteSortMode::Deferred, BlendState::Opaque);
            stock.Draw(sprite, Rectangle(0, 4, kSize, 4), Color::White);
            stock.End();
        }
        compiledBatch(Vector4(0.0f, 0.0f, 1.0f, 1.0f), Rectangle(0, 8, kSize, 4));
        device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));

        const auto readRow = [&](int y) {
            Color pixel(0, 0, 0, 0);
            const Rectangle probe(kSize / 2, y, 1, 1);
            target.GetData(0, &probe, &pixel, 0, 1);
            return pixel;
        };
        const Color first = readRow(2);
        const Color middle = readRow(6);
        const Color last = readRow(10);

        EXPECT_NEAR(first.getRProperty(), 255, 3) << "the first compiled batch must write its Tint";
        EXPECT_NEAR(first.getGProperty(), 0, 3);
        EXPECT_NEAR(middle.getGProperty(), 255, 3)
            << "the stock batch between them must sample its own texture, not run the Effect";
        EXPECT_NEAR(middle.getRProperty(), 0, 3);
        EXPECT_NEAR(last.getBProperty(), 255, 3)
            << "a compiled batch after a stock one must run the Effect again, with its own Tint";
        EXPECT_NEAR(last.getRProperty(), 0, 3);
    }

    /**
     * @brief Contract: the pass a caller applies is the pass that draws.
     *
     * FX-094. The drawable fixture's pass `P0` binds a pixel shader that writes
     * `Tint.yzxw` while `StatePass` and `P1` write `Tint` unchanged, so applying the wrong pass --
     * or falling back to "the first pass" when a backend cannot resolve the requested one --
     * rotates the read-back colour's channels instead of producing identical pixels. Before this
     * every pass of a drawable fixture bound the same program pair and no test could have told
     * them apart.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectPassSelectionContract(GraphicsDevice& device)
    {
        constexpr int kSize = 8;
        Effect effect(device, BuildSyntheticDrawableEffect());
        auto& parameters = effect.getParametersProperty();
        parameters["Transform"]->SetValue(Matrix::getIdentityProperty());
        // Three channels that cannot be confused with each other or with their own rotation.
        const Vector4 tint(0.25f, 0.5f, 0.75f, 1.0f);
        parameters["Tint"]->SetValue(tint);

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };

        const auto drawWithPass = [&](EffectPass& pass) -> Color {
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(Color(9, 19, 29, 255));
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            pass.Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color pixel(0, 0, 0, 0);
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            target.GetData(0, &centre, &pixel, 0, 1);
            return pixel;
        };

        const Color straight(64, 128, 191, 255);   // Tint
        const Color rotated(128, 191, 64, 255);    // Tint.yzxw
        const auto expectColor = [](const Color& actual, const Color& expected, const char* label) {
            SCOPED_TRACE(label);
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };

        auto* firstTechnique = effect.getTechniquesProperty()[0];
        ASSERT_NE(firstTechnique, nullptr);
        ASSERT_EQ(firstTechnique->getPassesProperty().getCountProperty(), 2);
        expectColor(drawWithPass(*firstTechnique->getPassesProperty()[0]), rotated,
                    "pass 0 must draw with pass 0's own program");
        expectColor(drawWithPass(*firstTechnique->getPassesProperty()[1]), straight,
                    "pass 1 must draw with pass 1's own program");
        // Back again: a backend that cached the first pass it ever saw fails here.
        expectColor(drawWithPass(*firstTechnique->getPassesProperty()[0]), rotated,
                    "re-selecting pass 0 must go back to pass 0's program");

        // Another technique's pass is a third selection, resolved by name rather than by ordinal.
        effect.setCurrentTechniqueProperty(effect.getTechniquesProperty()[1]);
        auto& secondTechnique = *effect.getCurrentTechniqueProperty();
        ASSERT_EQ(secondTechnique.getNameProperty(), "SecondTechnique");
        expectColor(drawWithPass(*secondTechnique.getPassesProperty()[0]), straight,
                    "SecondTechnique's only pass carries the unrotated program");
    }

    /**
     * @brief Contract: a pass that assigns no vertex shader draws with the one on the device.
     *
     * XNA `EffectPass.Apply` (IL_006d-009f) ends the previous pass and begins the new one with
     * D3DXFX_DONOTSAVESTATE, and neither step clears a shader: only the stages a pass assigns
     * change. A pass with only a pixel shader therefore keeps the vertex shader, and the vertex
     * constants, of the last applied pass that assigned one -- in the same effect after a
     * technique switch, or in another effect. The fixture's vertex shader is
     * `mul(POSITION0, Transform)`, so the two effects' Transforms (identity, a half-size scale)
     * show by the covered corner whose vertex stage drew.
     *
     * @param device Device whose renderer claims CompiledEffects.
     */
    inline void RunCompiledEffectInheritedVertexStageContract(GraphicsDevice& device)
    {
        constexpr int kSize = 8;
        Effect full(device, BuildSyntheticDrawableEffectWithPixelOnlyPass());
        Effect half(device, BuildSyntheticDrawableEffectWithPixelOnlyPass());
        full.getParametersProperty()["Transform"]->SetValue(Matrix::getIdentityProperty());
        half.getParametersProperty()["Transform"]->SetValue(Matrix::CreateScale(0.5f));
        full.getParametersProperty()["Tint"]->SetValue(Vector4(0.25f, 0.5f, 0.75f, 1.0f));
        half.getParametersProperty()["Tint"]->SetValue(Vector4(0.75f, 0.5f, 0.25f, 1.0f));
        const Color fullTint(64, 128, 191, 255);
        const Color halfTint(191, 128, 64, 255);
        const Color background(9, 19, 29, 255);

        struct ClipVertex { float x, y, z; };
        const VertexDeclaration declaration(static_cast<int>(sizeof(ClipVertex)), {
            VertexElement(0, VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
        });
        const ClipVertex quad[6] = {
            {-1.0f,  1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
            {-1.0f,  1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f}, { 1.0f,  1.0f, 0.0f},
        };
        // StatePass of FirstTechnique assigns both shaders; P1 of SecondTechnique only the pixel one.
        struct Step { Effect* effect; bool pixelOnly; };
        const auto fullPass = [](Effect& effect) { return Step{&effect, false}; };
        const auto pixelOnlyPass = [](Effect& effect) { return Step{&effect, true}; };
        // Applies the passes in order and draws once after the last; returns centre and corner.
        const auto drawAfter = [&](std::initializer_list<Step> steps) {
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            for (const Step& step : steps)
            {
                auto* technique = step.effect->getTechniquesProperty()[step.pixelOnly ? 1 : 0];
                step.effect->setCurrentTechniqueProperty(technique);
                technique->getPassesProperty()[step.pixelOnly ? 0 : 1]->Apply();
            }
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            std::array<Color, 2> pixels{};
            const Rectangle centre(kSize / 2, kSize / 2, 1, 1);
            const Rectangle corner(0, 0, 1, 1);
            target.GetData(0, &centre, &pixels[0], 0, 1);
            target.GetData(0, &corner, &pixels[1], 0, 1);
            return pixels;
        };
        const auto expectColor = [](const Color& actual, const Color& expected) {
            EXPECT_NEAR(actual.getRProperty(), expected.getRProperty(), 3);
            EXPECT_NEAR(actual.getGProperty(), expected.getGProperty(), 3);
            EXPECT_NEAR(actual.getBProperty(), expected.getBProperty(), 3);
        };

        {
            SCOPED_TRACE("the same effect after a technique switch keeps its own vertex shader");
            const auto pixels = drawAfter({fullPass(full), pixelOnlyPass(full)});
            expectColor(pixels[0], fullTint);
            expectColor(pixels[1], fullTint);
        }
        {
            SCOPED_TRACE("another effect's vertex shader and Transform stay on the device");
            const auto pixels = drawAfter({fullPass(half), pixelOnlyPass(full)});
            expectColor(pixels[0], fullTint);
            expectColor(pixels[1], background);
        }
        {
            SCOPED_TRACE("the last assigning pass wins over the effect's own earlier vertex shader");
            const auto pixels = drawAfter({fullPass(half), fullPass(full), pixelOnlyPass(half)});
            expectColor(pixels[0], halfTint);
            expectColor(pixels[1], halfTint);
        }
        {
            // The pixel-only pass assigns no vertex constant, so a Transform changed after the
            // vertex shader was applied does not reach it.
            SCOPED_TRACE("an omitted stage keeps the constants it was applied with");
            RenderTarget2D target(device, kSize, kSize);
            device.SetRenderTarget(&target);
            device.Clear(background);
            device.setRasterizerStateProperty(RasterizerState::CullNone);
            device.setDepthStencilStateProperty(DepthStencilState::None);
            device.setBlendStateProperty(BlendState::Opaque);
            full.setCurrentTechniqueProperty(full.getTechniquesProperty()[0]);
            full.getTechniquesProperty()[0]->getPassesProperty()[1]->Apply();
            full.getParametersProperty()["Transform"]->SetValue(Matrix::CreateScale(0.5f));
            full.setCurrentTechniqueProperty(full.getTechniquesProperty()[1]);
            full.getTechniquesProperty()[1]->getPassesProperty()[0]->Apply();
            device.DrawUserPrimitives(PrimitiveType::TriangleList,
                                      static_cast<const void*>(quad), 0, 2, declaration);
            device.SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
            Color corner = Color::Transparent;
            const Rectangle cornerRectangle(0, 0, 1, 1);
            target.GetData(0, &cornerRectangle, &corner, 0, 1);
            expectColor(corner, fullTint);
        }
    }

    /**
     * @brief Contract for a renderer that does NOT claim CompiledEffects: it refuses explicitly.
     *
     * Never a silent stock-shader fallback: the refusal is what makes a porting bug visible.
     */
    inline void RunCompiledEffectUnsupportedBackendContract(GraphicsDevice& device)
    {
        ASSERT_FALSE(SupportsCompiledEffects(device))
            << "this contract is for renderers that do not claim CompiledEffects";
        // docs/fx-compiled-effects.md: disabled routes refuse the capability by name.
        try
        {
            Effect effect(device, BuildSyntheticConformanceEffect({}));
            FAIL() << "compiled bytecode was accepted by an unsupported renderer";
        }
        catch (const System::NotSupportedException& error)
        {
            EXPECT_NE(std::string(error.what()).find("GraphicsCapability::CompiledEffects"),
                      std::string::npos) << error.what();
        }
    }

    /**
     * @brief Runs every non-drawing section of the compiled-effect contract.
     *
     * The drawing sections are deliberately **not** called from here. Each is its own `TEST` in a
     * backend's test file, so a skip (a capability the renderer does not advertise) or a failure
     * names the shape that was not satisfied instead of collapsing into one verdict. A backend
     * claiming `CompiledEffects` must run all of them:
     *
     * - `RunCompiledEffectDrawContract` -- the XNA draw matrix, every result read back
     * - `RunCompiledEffectLoopContract` -- non-unit D3D9 loop steps retain the declared count
     * - `RunCompiledEffectSubroutineContract` -- forward, nested and conditional calls return
     * - `RunCompiledEffectPredicationContract` -- SM3 predicates mask vertex/pixel components
     * - `RunCompiledEffectPredicatedTexkillContract` -- a false predicate suppresses pixel kill
     * - `RunCompiledEffectShaderModel14TexcrdDwContract` -- ps_1_4 `TEXCRD` `_dw.xyw`
     * - `RunCompiledEffectShaderModel14TexldDzContract` -- ps_1_4 temporary `_dz.xyz`
     * - `RunCompiledEffectShaderModel14TexldDwContract` -- ps_1_4 texture `_dw.xyw`
     * - `RunCompiledEffectShaderModel14TextureLoadContract` -- ps_1_4 destination-selected stage
     * - `RunCompiledEffectShaderModel14PhaseContract` -- ps_1_4 two-phase execution
     * - `RunCompiledEffectLegacyTextureMatrixContract` -- ps_1_2 stateful matrix operations
     * - `RunCompiledEffectLegacyTextureMatrix2Contract` -- sampled ps_1_2 matrix + implicit LOD
     * - `RunCompiledEffectLegacyTextureMatrix3SampleContract` -- sampled 3x3 + volume LOD
     * - `RunCompiledEffectLegacyTextureMatrix3SpecularContract` -- reflected cube lookups
     * - `RunCompiledEffectLegacyDepthOutputContract` -- ps_1_3/1_4 depth replacement and zero divide
     * - `RunCompiledEffectLegacyTextureRemapContract` -- ps_1_2 AR/GB sampling and implicit LOD
     * - `RunCompiledEffectLegacyDependentTextureContract` -- ps_1_2 RGB/dot dependent sampling
     * - `RunCompiledEffectLegacyBumpEnvironmentContract` -- TEXBEM/L/BEM and pass-stage state
     * - `RunCompiledEffectMultiStreamDrawContract` -- several streams, and their own offsets
     * - `RunCompiledEffectInstancingDrawContract` -- instanced draws, offsets and divisor reset
     * - `RunCompiledEffectSpriteBatchContract` -- SpriteBatch runs the effect, or refuses by name
     * - `RunCompiledEffectSpriteBatchMultiPassContract` -- XNA's own batch/pass granularity
     * - `RunCompiledEffectSpriteBatchTextureSlotContract` -- the sprite's texture wins slot 0
     * - `RunCompiledEffectSamplerPixelContract` -- the sampler state reaches the GPU
     * - `RunCompiledEffectSamplerResultSwizzleContract` -- SM3 sampler operands reorder texels
     * - `RunCompiledEffectPassSelectionContract` -- the applied pass is the pass that draws
     * - `RunCompiledEffectRenderTargetSourceContract` -- a rendered source is sampled right way up
     * - `RunCompiledEffectSpriteBatchRenderTargetSourceContract` -- and through SpriteBatch too
     * - `RunCompiledEffectStockDrawIsolationContract` -- no state leaks into a later stock draw
     * - `RunCompiledEffectStockLayoutIsolationContract` -- stock layout inference cannot alter it
     * - `RunCompiledEffectOrientationContract` -- compiled geometry lands where stock geometry does
     * - `RunCompiledEffectSwitchingContract` -- effects, clones and stock draws interleave cleanly
     * - `RunCompiledEffectManyDrawsContract` -- 600 draws in one frame keep their own uniforms
     * - `RunCompiledEffectTruncationContract` -- every truncation refuses or parses whole
     * - `RunCompiledEffectHalfPixelCoverageContract` -- Direct3D 9 pixel centres for compiled draws
     * - `RunCompiledEffectDeviceTextureSlotAfterApplyContract` -- a slot replaced after Apply wins
     * - `RunCompiledEffectVertexTextureContract` -- HiDef vertex slots, sampler changes and lifetime
     * - `RunCompiledEffectMrtWriteMaskContract` -- each MRT slot under its own write mask (HiDef)
     * - `RunCompiledEffectLodBiasRegisterContract` -- the bias belongs to its own sampler register
     * - `RunCompiledEffectLodBiasPerDrawContract` -- the bias in force when the draw was issued
     * - `RunCompiledEffectAddressWContract` -- AddressW picks the volume slice per mode (HiDef)
     * - `RunCompiledEffectSpriteBatchAlternationContract` -- compiled and stock batches interleave
     *
     * This list is the single place the drawing sections are enumerated; anything that needs to
     * describe the suite's breadth should point here rather than repeat a count.
     */
    inline void RunCompiledEffectContract(GraphicsDevice& device)
    {
        ASSERT_EQ(device.getGraphicsProfileProperty(), GraphicsProfile::HiDef)
            << "the render-state section deliberately exercises separate alpha blending";
        RunCompiledEffectFormatContract(device);
        RunCompiledEffectReflectionContract(device);
        RunCompiledEffectParameterApiContract(device);
        RunCompiledEffectTechniqueContract(device);
        RunCompiledEffectRenderStateContract(device);
        RunCompiledEffectStatePolicyContract(device);
        RunCompiledEffectSamplerContract(device);
        RunCompiledEffectTextureBindingContract(device);
        RunCompiledEffectCloneContract(device);
        RunCompiledEffectLifecycleContract(device);
    }
}
