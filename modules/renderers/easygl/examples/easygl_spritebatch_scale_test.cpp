// SPDX-License-Identifier: MS-PL
// Task 418: EasyGL SpriteBatch scalar/Vector2 scale overload pixel test.
//
// Verifies SpriteBatch::Draw(texture, position, sourceRectangle, color, rotation, origin, scale,
// effects, layerDepth) -- both the scalar float and Vector2 scale overloads -- actually resize
// the drawn sprite's on-screen destination rectangle by the given factor(s) relative to the
// source rectangle (SpriteBatch.cpp: destRect.Width/Height = sourceRect.Width/Height * scale).
//
// Design: a single 20x20 solid-Red texture, drawn twice against a Green background.
//
//   Draw 1 (scalar overload): position=(50,50), scale=3.0f -> expected 60x60 destination
//     rectangle spanning screen x:[50,110), y:[50,110).
//   Draw 2 (Vector2 overload): position=(200,50), scale=(2.0f,4.0f) (non-uniform) -> expected
//     40x80 destination rectangle spanning screen x:[200,240), y:[50,130).
//
// Check points for Draw 2 are chosen to discriminate a correct non-uniform implementation from
// 2 plausible bugs: using only scale.X for both axes (would give 40x40, edge y=90) and using
// only scale.Y for both axes (would give 80x80, edge x=280).
//
//   (100,100) -> Red   : well inside the scalar-scaled 60x60 box.
//   (115, 80) -> Green : just past the scalar box's real right edge (110); a too-large scale
//                        (or ignored scale, sprite would stay 20x20) would wrongly show Red here.
//   (220,110) -> Red   : inside the correct 40x80 box; a "scale.X used for both axes" bug (40x40,
//                        edge y=90) would wrongly show Green here (110 > 90).
//   (245, 70) -> Green : just past the correct box's real right edge (240); a "scale.Y used for
//                        both axes" bug (80x80, edge x=280) would wrongly show Red here.
//   ( 50,250) -> Green : far from both sprites, pure background sanity check.
//
// Exit code 0 = all PASS, 1 = at least one FAIL.

#include "Microsoft/Xna/Framework/Game.hpp"
#include "Microsoft/Xna/Framework/Color.hpp"
#include "Microsoft/Xna/Framework/GraphicsDeviceManager.hpp"
#include "Microsoft/Xna/Framework/Matrix.hpp"
#include "Microsoft/Xna/Framework/Rectangle.hpp"
#include "Microsoft/Xna/Framework/Vector2.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteEffects.hpp"
#include "Microsoft/Xna/Framework/Graphics/SpriteBatch.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"

#include <cstdio>
#include <memory>
#include <optional>
#include <vector>

using namespace Microsoft::Xna::Framework;
using namespace Microsoft::Xna::Framework::Graphics;

static bool colourMatch(Color got, Color want, int tol = 60)
{
    return std::abs((int)got.getRProperty()  - (int)want.getRProperty())  <= tol
        && std::abs((int)got.getGProperty()  - (int)want.getGProperty())  <= tol
        && std::abs((int)got.getBProperty()  - (int)want.getBProperty())  <= tol;
}

static const Color kRed   (255,   0,   0, 255);
static const Color kGreen (  0, 255,   0, 255);

class SpriteBatchScaleTest : public Game
{
    std::unique_ptr<GraphicsDeviceManager> gdm_;
    std::unique_ptr<SpriteBatch>           sb_;
    std::unique_ptr<Texture2D>             tex_;

    bool done_   = false;
    int  result_ = 0;

protected:
    void Initialize() override
    {
        Game::Initialize();
        auto& dev = getGraphicsDeviceProperty();
        sb_ = std::make_unique<SpriteBatch>(dev);

        tex_ = std::make_unique<Texture2D>(dev, 20, 20);
        std::vector<Color> pixels(20 * 20, kRed);
        tex_->SetData(pixels.data(), static_cast<int>(pixels.size()));
    }

    void Draw(const GameTime&) override
    {
        if (done_) return;
        done_ = true;

        auto& dev = getGraphicsDeviceProperty();
        dev.Clear(kGreen);
        dev.setBlendStateProperty(BlendState::Opaque);

        sb_->Begin(SpriteSortMode::Deferred,
                   BlendState::Opaque,
                   const_cast<SamplerState*>(&SamplerState::PointClamp),
                   nullptr, nullptr, nullptr, Matrix::getIdentityProperty());

        // Scalar scale overload: 20x20 source * 3.0f -> 60x60 destination.
        sb_->Draw(*tex_, Vector2(50.0f, 50.0f), std::optional<Rectangle>{}, Color::White,
                  0.0f, Vector2::getZeroProperty(), 3.0f, SpriteEffects::None, 0.0f);

        // Vector2 (non-uniform) scale overload: 20x20 source * (2,4) -> 40x80 destination.
        sb_->Draw(*tex_, Vector2(200.0f, 50.0f), std::optional<Rectangle>{}, Color::White,
                  0.0f, Vector2::getZeroProperty(), Vector2(2.0f, 4.0f), SpriteEffects::None, 0.0f);

        sb_->End();

        struct Check { int x; int y; Color want; const char* label; };
        const Check checks[] = {
            { 100, 100, kRed,   "Scalar scale (3.0): interior -> Red" },
            { 115,  80, kGreen, "Scalar scale (3.0): just past right edge -> Green" },
            { 220, 110, kRed,   "Vector2 scale (2,4): interior -> Red (rules out X-for-both bug)" },
            { 245,  70, kGreen, "Vector2 scale (2,4): just past right edge -> Green (rules out Y-for-both bug)" },
            {  50, 250, kGreen, "Far from both sprites -> Green background" },
        };

        for (const auto& c : checks)
        {
            Color px(0, 0, 0, 0);
            Rectangle reg(c.x, c.y, 1, 1);
            dev.GetBackBufferData(&reg, &px, 0, 1);
            const bool ok = colourMatch(px, c.want);
            std::printf("[%s] %s: got=(%d,%d,%d)\n",
                ok ? "PASS" : "FAIL", c.label,
                px.getRProperty(), px.getGProperty(), px.getBProperty());
            if (!ok) result_ = 1;
        }

        Exit();
    }

public:
    SpriteBatchScaleTest()
    {
        gdm_ = std::make_unique<GraphicsDeviceManager>(this);
        gdm_->setGraphicsProfileProperty(GraphicsProfile::HiDef);
        gdm_->setPreferredBackBufferWidthProperty(400);
        gdm_->setPreferredBackBufferHeightProperty(300);
    }

    int getResult() const { return result_; }
};

int main()
{
    SpriteBatchScaleTest game;
    game.Run();
    return game.getResult();
}
