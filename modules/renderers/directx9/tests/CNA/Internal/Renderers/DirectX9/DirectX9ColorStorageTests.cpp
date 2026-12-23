// SPDX-License-Identifier: MS-PL
// SurfaceFormat::Color where the driver has D3DFMT_A8B8G8R8 and where it has not. The second case
// (seen on VirtualBox's Windows driver, which fails CreateTexture with D3DERR_INVALIDCALL) is
// forced with CNA_DEBUG_D3D9_NO_A8B8G8R8, so any adapter runs both.
#if defined(CNA_RENDERER_DIRECTX9) || defined(CNA_RENDERER_PRESENT_DIRECTX9)
#include "System/Environment.hpp" // before windows.h, whose macro would rename its method
#include "Microsoft/Xna/Framework/Color.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsAdapter.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsProfile.hpp"
#include "Microsoft/Xna/Framework/Graphics/PresentationParameters.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTarget2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTargetCube.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteBatch.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"
#include "Microsoft/Xna/Framework/Rectangle.hpp"
#include "Microsoft/Xna/Framework/Vector2.hpp"
// First: it reaches CNA/Logger.hpp, whose ERROR must be declared before windows.h defines its own.
#include "CNA/Internal/Renderers/DirectX9/DirectX9Renderer.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9ProfileCapabilities.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9RenderTargets.hpp"
#include "CNA/Internal/Renderers/DirectX9/D3D9Textures.hpp"
#include <gtest/gtest.h>
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#undef SetEnvironmentVariable

namespace
{
using namespace Microsoft::Xna::Framework;
using namespace Microsoft::Xna::Framework::Graphics;
using namespace CNA::Internal::Renderers;
using namespace CNA::Internal::Renderers::DirectX9;

constexpr const char* kNoA8B8G8R8 = "CNA_DEBUG_D3D9_NO_A8B8G8R8";
constexpr int kColor = static_cast<int>(SurfaceFormat::Color);

// Four texels whose channels all differ, so that any exchanged pair shows.
const std::array<Color, 4> kTexels{Color(200, 100, 50, 255), Color(1, 2, 3, 255),
                                   Color(255, 0, 0, 255), Color(0, 60, 255, 255)};

std::vector<std::uint8_t> Bytes(int first, int count)
{
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(count) * 4);
    for (std::size_t i = 0; i < bytes.size(); ++i)
        bytes[i] = static_cast<std::uint8_t>(first + static_cast<int>(i));
    return bytes;
}

/// The parameter is whether A8B8G8R8 is withheld.
class DirectX9ColorStorage : public testing::TestWithParam<bool>
{
protected:
    std::unique_ptr<GraphicsDevice> device;
    DirectX9Renderer* renderer = nullptr;

    void SetUp() override
    {
        System::Environment::SetEnvironmentVariable(kNoA8B8G8R8, GetParam() ? "1" : "");
        device = std::make_unique<GraphicsDevice>(
            GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef,
            PresentationParameters::CreateWindowedEXT(64, 64));
        renderer = dynamic_cast<DirectX9Renderer*>(&device->GetRenderer());
        if (!renderer) GTEST_SKIP() << "requires the selected DIRECTX9 renderer";
        if (!GetParam() && Storage(0, D3DRTYPE_TEXTURE).swapRedBlue)
            GTEST_SKIP() << "this driver has no A8B8G8R8; the other parameter covers it";
    }
    void TearDown() override
    {
        device.reset();
        System::Environment::SetEnvironmentVariable(kNoA8B8G8R8, "");
    }
    D3D9StorageFormatEXT Storage(DWORD usage, D3DRESOURCETYPE type) const
    {
        return ResolveStorageFormatEXT(renderer->GetDeviceEXT(), kColor, usage, type);
    }
};

TEST_P(DirectX9ColorStorage, OnlyColorIsReplacedAndOnlyWhenItMustBe)
{
    for (const auto type : {D3DRTYPE_TEXTURE, D3DRTYPE_CUBETEXTURE, D3DRTYPE_VOLUMETEXTURE})
    {
        const auto storage = Storage(0, type);
        EXPECT_EQ(storage.swapRedBlue, GetParam());
        EXPECT_EQ(storage.format, GetParam() ? D3DFMT_A8R8G8B8 : D3DFMT_A8B8G8R8);
    }
    const auto bgra = ResolveStorageFormatEXT(
        renderer->GetDeviceEXT(), static_cast<int>(SurfaceFormat::ColorBgraEXT), 0,
        D3DRTYPE_TEXTURE);
    EXPECT_EQ(bgra.format, D3DFMT_A8R8G8B8);
    EXPECT_FALSE(bgra.swapRedBlue);
    EXPECT_EQ(ResolveStorageFormatEXT(renderer->GetDeviceEXT(),
                                      static_cast<int>(SurfaceFormat::Bgr565), 0,
                                      D3DRTYPE_TEXTURE).format, D3DFMT_R5G6B5);

    // What a game asks before it creates anything does not depend on the storage.
    EXPECT_EQ(renderer->ClassifySurfaceFormatEXT(kColor), RendererFormatVerdict::Supported);
    EXPECT_EQ(renderer->ClassifyTextureCubeFormatEXT(kColor), RendererFormatVerdict::Supported);
    EXPECT_EQ(renderer->ClassifyTexture3DFormatEXT(kColor), RendererFormatVerdict::Supported);
    EXPECT_EQ(renderer->ClassifyRenderTargetFormatEXT(kColor), RendererFormatVerdict::Supported);
    EXPECT_EQ(renderer->ClassifyRenderTargetCubeFormatEXT(kColor),
              RendererFormatVerdict::Supported);
    SurfaceFormat selected; DepthFormat depth; int samples = -1;
    EXPECT_TRUE(GraphicsAdapter::getDefaultAdapterProperty().QueryRenderTargetFormat(
        GraphicsProfile::HiDef, SurfaceFormat::Color, DepthFormat::None, 0, selected, depth,
        samples));
    EXPECT_EQ(selected, SurfaceFormat::Color);
}

TEST_P(DirectX9ColorStorage, TextureLevelsAreStoredInTheOrderOfTheirFormat)
{
    ImageData image;
    image.width = image.height = 2;
    image.mipLevels = 2;
    image.surfaceFormat = kColor;
    image.pixels = Bytes(10, 4);
    auto texture = renderer->CreateTexture(image);
    const std::uint8_t small[]{90, 91, 92, 93};
    texture->UpdatePixelsLevel(1, small, 1, 1);

    auto* native = dynamic_cast<D3D9TextureRenderer&>(*texture).GetTextureEXT();
    const bool swap = GetParam();
    const auto expectTexel = [&](const std::uint8_t* at, int first) {
        EXPECT_EQ(at[0], first + (swap ? 2 : 0));
        EXPECT_EQ(at[1], first + 1);
        EXPECT_EQ(at[2], first + (swap ? 0 : 2));
        EXPECT_EQ(at[3], first + 3);
    };
    D3DLOCKED_RECT locked{};
    ASSERT_TRUE(SUCCEEDED(native->LockRect(0, &locked, nullptr, D3DLOCK_READONLY)));
    expectTexel(static_cast<const std::uint8_t*>(locked.pBits), 10);
    expectTexel(static_cast<const std::uint8_t*>(locked.pBits) + locked.Pitch + 4, 22);
    native->UnlockRect(0);
    ASSERT_TRUE(SUCCEEDED(native->LockRect(1, &locked, nullptr, D3DLOCK_READONLY)));
    expectTexel(static_cast<const std::uint8_t*>(locked.pBits), 90);
    native->UnlockRect(1);
}

TEST_P(DirectX9ColorStorage, CubeAndVolumeTransfersReturnTheUploadedBytes)
{
    D3D9TextureCubeRenderer cube(renderer->GetDeviceEXT(), 2, false, kColor);
    D3D9Texture3DRenderer volume(renderer->GetDeviceEXT(), 2, 2, 2, false, kColor);
    for (int face = 0; face < 6; ++face)
    {
        const auto bytes = Bytes(face * 16, 4);
        ASSERT_TRUE(cube.SetData(face, 0, 0, 0, 2, 2, bytes.data(), 16));
    }
    for (int face = 0; face < 6; ++face)
    {
        std::vector<std::uint8_t> actual(16);
        ASSERT_TRUE(cube.GetData(face, 0, 0, 0, 2, 2, actual.data(), 16));
        EXPECT_EQ(actual, Bytes(face * 16, 4));
    }
    const auto bytes = Bytes(3, 8);
    ASSERT_TRUE(volume.SetData(0, 0, 0, 0, 2, 2, 2, bytes.data(), 32));
    std::vector<std::uint8_t> actual(32);
    ASSERT_TRUE(volume.GetData(0, 0, 0, 0, 2, 2, 2, actual.data(), 32));
    EXPECT_EQ(actual, bytes);
}

TEST_P(DirectX9ColorStorage, DrawnColorsKeepTheirChannels)
{
    Texture2D texture(*device, 2, 2);
    texture.SetData(kTexels.data(), static_cast<int>(kTexels.size()));

    // Texture -> render target -> render target: the second step samples a rendered surface.
    RenderTarget2D first(*device, 2, 2), second(*device, 2, 2);
    SpriteBatch batch(*device);
    const auto draw = [&](Texture2D& source) {
        batch.Begin(SpriteSortMode::Immediate, BlendState::Opaque, &SamplerState::PointClamp,
                    nullptr, nullptr);
        batch.Draw(source, Vector2(0, 0), Color::White);
        batch.End();
    };
    std::array<Color, 4> actual{};
    device->SetRenderTarget(&first);
    draw(texture);
    device->SetRenderTarget(&second);
    draw(first);
    device->SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
    first.GetData(actual.data(), 4);
    EXPECT_EQ(actual, kTexels);
    second.GetData(actual.data(), 4);
    EXPECT_EQ(actual, kTexels);

    // And onto the back buffer.
    device->Clear(Color::Black);
    draw(second);
    const Microsoft::Xna::Framework::Rectangle region(0, 0, 2, 2); // GDI has a Rectangle too
    device->GetBackBufferData(&region, actual.data(), 0, 4);
    EXPECT_EQ(actual, kTexels);
}

// Microsoft's runtime draws nothing outside a scene, while Wine and DXVK do. All of them refuse a
// second BeginScene(), which is how this sees that the renderer has its own open.
TEST_P(DirectX9ColorStorage, DrawsHappenInsideASceneThatPresentCloses)
{
    IDirect3DDevice9* native = renderer->GetDeviceEXT();
    Texture2D texture(*device, 2, 2);
    texture.SetData(kTexels.data(), static_cast<int>(kTexels.size()));
    SpriteBatch batch(*device);
    for (int frame = 0; frame < 2; ++frame)
    {
        batch.Begin();
        batch.Draw(texture, Vector2(0, 0), Color::White);
        batch.End();
        EXPECT_EQ(native->BeginScene(), D3DERR_INVALIDCALL) << "no scene was open for the draw";
        renderer->Present();
        ASSERT_EQ(native->BeginScene(), D3D_OK) << "the scene was still open after Present()";
        ASSERT_EQ(native->EndScene(), D3D_OK);
    }
}

TEST_P(DirectX9ColorStorage, RenderTargetUploadsMipsAndSamplesKeepTheirChannels)
{
    const auto bytes = Bytes(40, 16);
    for (const int samples : {0, 4})
    {
        auto target = renderer->CreateRenderTarget2DEXT(4, 4, 0, true, true, samples, kColor);
        target->UpdatePixels(bytes.data(), 16);
        std::vector<std::uint8_t> actual(bytes.size());
        ASSERT_TRUE(target->GetData(0, 0, 0, 4, 4, actual.data(), 64));
        EXPECT_EQ(actual, bytes);

        renderer->SetRenderTarget2D(target.get());
        renderer->Clear(1.0f, 0.0f, 0.2f, 1.0f);
        renderer->SetRenderTarget2D(nullptr);
        for (int level = 0; level < 3; ++level)
        {
            std::uint8_t texel[4]{};
            ASSERT_TRUE(target->GetData(level, 0, 0, 1, 1, texel, 4));
            EXPECT_EQ(texel[0], 255);
            EXPECT_EQ(texel[1], 0);
            EXPECT_EQ(texel[2], 51);
            EXPECT_EQ(texel[3], 255);
        }
    }
}

TEST_P(DirectX9ColorStorage, CubeTargetFacesReadBackTheirClearColor)
{
    RenderTargetCube cube(*device, 4, false, SurfaceFormat::Color, DepthFormat::None, 0,
                          RenderTargetUsage::PreserveContents);
    device->SetRenderTarget(&cube, CubeMapFace::NegativeZ);
    device->Clear(kTexels[0]);
    device->SetRenderTarget(static_cast<RenderTarget2D*>(nullptr));
    std::array<Color, 16> actual{};
    cube.GetData(CubeMapFace::NegativeZ, actual.data(), 16);
    for (const auto& pixel : actual) EXPECT_EQ(pixel, kTexels[0]);
}

INSTANTIATE_TEST_SUITE_P(Drivers, DirectX9ColorStorage, testing::Bool(),
                         [](const auto& info) {
                             return info.param ? "WithoutA8B8G8R8" : "WithA8B8G8R8";
                         });
}
#endif
