// SPDX-License-Identifier: MS-PL

#include <gtest/gtest.h>
#include <cmath>
#include "Microsoft/Xna/Framework/Vector2.hpp"
#include "Microsoft/Xna/Framework/Matrix.hpp"
#include "Microsoft/Xna/Framework/Quaternion.hpp"

using Microsoft::Xna::Framework::Matrix;
using Microsoft::Xna::Framework::Quaternion;
using Microsoft::Xna::Framework::Vector2;

// --- Static constants ---

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, ZeroHasBothComponentsZero)
{
    EXPECT_FLOAT_EQ(Vector2::getZeroProperty().X, 0.0f);
    EXPECT_FLOAT_EQ(Vector2::getZeroProperty().Y, 0.0f);
}

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, OneHasBothComponentsOne)
{
    EXPECT_FLOAT_EQ(Vector2::getOneProperty().X, 1.0f);
    EXPECT_FLOAT_EQ(Vector2::getOneProperty().Y, 1.0f);
}

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, UnitXAndUnitY)
{
    EXPECT_FLOAT_EQ(Vector2::getUnitXProperty().X, 1.0f);
    EXPECT_FLOAT_EQ(Vector2::getUnitXProperty().Y, 0.0f);
    EXPECT_FLOAT_EQ(Vector2::getUnitYProperty().X, 0.0f);
    EXPECT_FLOAT_EQ(Vector2::getUnitYProperty().Y, 1.0f);
}

// --- Construction ---

static_assert(Vector2().X == 0);
static_assert(Vector2().Y == 0);

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, DefaultConstructorIsZero)
{
    Vector2 v;
    EXPECT_FLOAT_EQ(v.X, 0.0f);
    EXPECT_FLOAT_EQ(v.Y, 0.0f);
}

static_assert(Vector2(5.0, 9.0).X == 5.0);
static_assert(Vector2(3.0, 8.0).Y == 8.0);

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, TwoComponentConstructor)
{
    Vector2 v(3.0f, 4.0f);
    EXPECT_FLOAT_EQ(v.X, 3.0f);
    EXPECT_FLOAT_EQ(v.Y, 4.0f);
}

static_assert(Vector2(5.0).X == 5.0);
static_assert(Vector2(5.0).Y == 5.0);

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, ScalarConstructorSetsBothComponents)
{
    Vector2 v(7.0f);
    EXPECT_FLOAT_EQ(v.X, 7.0f);
    EXPECT_FLOAT_EQ(v.Y, 7.0f);
}

// --- Equals ---

TEST(Vector2Test, EqualsReturnsTrueForSameVector)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(1.0f, 2.0f);
    EXPECT_TRUE(a.Equals(b));
}

TEST(Vector2Test, EqualsReturnsFalseForDifferentVector)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(1.0f, 3.0f);
    EXPECT_FALSE(a.Equals(b));
}

// --- GetHashCode ---

TEST(Vector2Test, GetHashCodeEqualVectorsGiveEqualHash)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(1.0f, 2.0f);
    EXPECT_EQ(a.GetHashCode(), b.GetHashCode());
}

TEST(Vector2Test, GetHashCodeDifferentVectorsTypicallyDiffer)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(3.0f, 4.0f);
    EXPECT_NE(a.GetHashCode(), b.GetHashCode());
}

// --- ToString ---

TEST(Vector2Test, ToStringFormat)
{
    Vector2 v(1.0f, 2.0f);
    std::string s = v.ToString();
    EXPECT_NE(s.find("1"), std::string::npos);
    EXPECT_NE(s.find("2"), std::string::npos);
    EXPECT_NE(s.find("X"), std::string::npos);
    EXPECT_NE(s.find("Y"), std::string::npos);
    // FNA Vector2.ToString specifies the complete format.
    EXPECT_EQ(s, "{X:1 Y:2}");
}

// --- Length ---

TEST(Vector2Test, LengthOf3_4Is5)
{
    Vector2 v(3.0f, 4.0f);
    EXPECT_FLOAT_EQ(v.Length(), 5.0f);
}

TEST(Vector2Test, LengthSquaredOf3_4Is25)
{
    Vector2 v(3.0f, 4.0f);
    EXPECT_FLOAT_EQ(v.LengthSquared(), 25.0f);
}

TEST(Vector2Test, ZeroVectorHasZeroLength)
{
    EXPECT_FLOAT_EQ(Vector2::getZeroProperty().Length(), 0.0f);
}

// --- Normalize ---

TEST(Vector2Test, NormalizeInPlaceProducesUnitVector)
{
    Vector2 v(0.0f, 5.0f);
    v.Normalize();
    EXPECT_FLOAT_EQ(v.Length(), 1.0f);
    EXPECT_FLOAT_EQ(v.X, 0.0f);
    EXPECT_FLOAT_EQ(v.Y, 1.0f);
}

TEST(Vector2Test, NormalizeStaticPreservesOriginal)
{
    Vector2 original(3.0f, 4.0f);
    Vector2 result = Vector2::Normalize(original);
    EXPECT_FLOAT_EQ(result.Length(), 1.0f);
    EXPECT_FLOAT_EQ(original.X, 3.0f);
}

TEST(Vector2Test, NormalizeOutRef)
{
    Vector2 v(3.0f, 4.0f);
    Vector2 result;
    Vector2::Normalize(v, result);
    EXPECT_NEAR(result.Length(), 1.0f, 1e-6f);
}

// --- Arithmetic ---

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, AddTwoVectors)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(3.0f, 4.0f);
    Vector2 result = Vector2::Add(a, b);
    EXPECT_FLOAT_EQ(result.X, 4.0f);
    EXPECT_FLOAT_EQ(result.Y, 6.0f);
}

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, AddOutRef)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(3.0f, 4.0f);
    Vector2 result;
    Vector2::Add(a, b, result);
    EXPECT_FLOAT_EQ(result.X, 4.0f);
    EXPECT_FLOAT_EQ(result.Y, 6.0f);
}

TEST(Vector2Test, SubtractTwoVectors)
{
    Vector2 a(5.0f, 7.0f);
    Vector2 b(2.0f, 3.0f);
    Vector2 result = Vector2::Subtract(a, b);
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 4.0f);
}

TEST(Vector2Test, SubtractOutRef)
{
    Vector2 a(5.0f, 7.0f);
    Vector2 b(2.0f, 3.0f);
    Vector2 result;
    Vector2::Subtract(a, b, result);
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 4.0f);
}

TEST(Vector2Test, MultiplyByScalar)
{
    Vector2 v(2.0f, 3.0f);
    Vector2 result = Vector2::Multiply(v, 2.0f);
    EXPECT_FLOAT_EQ(result.X, 4.0f);
    EXPECT_FLOAT_EQ(result.Y, 6.0f);
}

TEST(Vector2Test, MultiplyScalarOutRef)
{
    Vector2 v(2.0f, 3.0f);
    Vector2 result;
    Vector2::Multiply(v, 2.0f, result);
    EXPECT_FLOAT_EQ(result.X, 4.0f);
    EXPECT_FLOAT_EQ(result.Y, 6.0f);
}

TEST(Vector2Test, MultiplyVectorByVector)
{
    Vector2 result = Vector2::Multiply(Vector2(2.0f, 3.0f), Vector2(4.0f, 5.0f));
    EXPECT_FLOAT_EQ(result.X, 8.0f);
    EXPECT_FLOAT_EQ(result.Y, 15.0f);
}

TEST(Vector2Test, MultiplyVectorByVectorOutRef)
{
    Vector2 result;
    Vector2::Multiply(Vector2(2.0f, 3.0f), Vector2(4.0f, 5.0f), result);
    EXPECT_FLOAT_EQ(result.X, 8.0f);
    EXPECT_FLOAT_EQ(result.Y, 15.0f);
}

TEST(Vector2Test, DivideByScalar)
{
    Vector2 v(4.0f, 6.0f);
    Vector2 result = Vector2::Divide(v, 2.0f);
    EXPECT_FLOAT_EQ(result.X, 2.0f);
    EXPECT_FLOAT_EQ(result.Y, 3.0f);
}

TEST(Vector2Test, DivideScalarOutRef)
{
    Vector2 v(4.0f, 6.0f);
    Vector2 result;
    Vector2::Divide(v, 2.0f, result);
    EXPECT_FLOAT_EQ(result.X, 2.0f);
    EXPECT_FLOAT_EQ(result.Y, 3.0f);
}

TEST(Vector2Test, DivideVectorByVector)
{
    Vector2 result = Vector2::Divide(Vector2(6.0f, 9.0f), Vector2(2.0f, 3.0f));
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 3.0f);
}

TEST(Vector2Test, DivideVectorByVectorOutRef)
{
    Vector2 result;
    Vector2::Divide(Vector2(6.0f, 9.0f), Vector2(2.0f, 3.0f), result);
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 3.0f);
}

// --- Negate ---

TEST(Vector2Test, NegateStaticFlipsBothComponents)
{
    Vector2 result = Vector2::Negate(Vector2(1.0f, -2.0f));
    EXPECT_FLOAT_EQ(result.X, -1.0f);
    EXPECT_FLOAT_EQ(result.Y, 2.0f);
}

TEST(Vector2Test, NegateOutRef)
{
    Vector2 result;
    Vector2::Negate(Vector2(3.0f, -4.0f), result);
    EXPECT_FLOAT_EQ(result.X, -3.0f);
    EXPECT_FLOAT_EQ(result.Y, 4.0f);
}

// --- Dot product ---

TEST(Vector2Test, DotOfOrthogonalVectorsIsZero)
{
    EXPECT_FLOAT_EQ(Vector2::Dot(Vector2::getUnitXProperty(), Vector2::getUnitYProperty()), 0.0f);
}

TEST(Vector2Test, DotOfParallelVectorsIsProduct)
{
    EXPECT_FLOAT_EQ(Vector2::Dot(Vector2(2.0f, 0.0f), Vector2(3.0f, 0.0f)), 6.0f);
}

TEST(Vector2Test, DotOutRef)
{
    float result = 0.0f;
    Vector2::Dot(Vector2(2.0f, 0.0f), Vector2(3.0f, 0.0f), result);
    EXPECT_FLOAT_EQ(result, 6.0f);
}

// --- Distance ---

TEST(Vector2Test, DistanceBetween3_4AndOriginIs5)
{
    EXPECT_FLOAT_EQ(Vector2::Distance(Vector2::getZeroProperty(), Vector2(3.0f, 4.0f)), 5.0f);
}

TEST(Vector2Test, DistanceOutRef)
{
    float result = 0.0f;
    Vector2::Distance(Vector2::getZeroProperty(), Vector2(3.0f, 4.0f), result);
    EXPECT_FLOAT_EQ(result, 5.0f);
}

TEST(Vector2Test, DistanceSquaredBetween3_4AndOriginIs25)
{
    EXPECT_FLOAT_EQ(Vector2::DistanceSquared(Vector2::getZeroProperty(), Vector2(3.0f, 4.0f)), 25.0f);
}

TEST(Vector2Test, DistanceSquaredOutRef)
{
    float result = 0.0f;
    Vector2::DistanceSquared(Vector2::getZeroProperty(), Vector2(3.0f, 4.0f), result);
    EXPECT_FLOAT_EQ(result, 25.0f);
}

// --- Lerp ---

TEST(Vector2Test, LerpAtZeroReturnsFirstVector)
{
    Vector2 result = Vector2::Lerp(Vector2::getZeroProperty(), Vector2::getOneProperty(), 0.0f);
    EXPECT_FLOAT_EQ(result.X, 0.0f);
    EXPECT_FLOAT_EQ(result.Y, 0.0f);
}

TEST(Vector2Test, LerpAtOneReturnsSecondVector)
{
    Vector2 result = Vector2::Lerp(Vector2::getZeroProperty(), Vector2::getOneProperty(), 1.0f);
    EXPECT_FLOAT_EQ(result.X, 1.0f);
    EXPECT_FLOAT_EQ(result.Y, 1.0f);
}

TEST(Vector2Test, LerpAtHalfReturnsMidpoint)
{
    Vector2 result = Vector2::Lerp(Vector2::getZeroProperty(), Vector2(4.0f, 2.0f), 0.5f);
    EXPECT_FLOAT_EQ(result.X, 2.0f);
    EXPECT_FLOAT_EQ(result.Y, 1.0f);
}

TEST(Vector2Test, LerpOutRef)
{
    Vector2 result;
    Vector2::Lerp(Vector2::getZeroProperty(), Vector2(4.0f, 2.0f), 0.5f, result);
    EXPECT_FLOAT_EQ(result.X, 2.0f);
    EXPECT_FLOAT_EQ(result.Y, 1.0f);
}

// --- SmoothStep ---

TEST(Vector2Test, SmoothStepAtZeroReturnsFirst)
{
    Vector2 result = Vector2::SmoothStep(Vector2::getZeroProperty(), Vector2::getOneProperty(), 0.0f);
    EXPECT_FLOAT_EQ(result.X, 0.0f);
    EXPECT_FLOAT_EQ(result.Y, 0.0f);
}

TEST(Vector2Test, SmoothStepAtOneReturnsSecond)
{
    Vector2 result = Vector2::SmoothStep(Vector2::getZeroProperty(), Vector2::getOneProperty(), 1.0f);
    EXPECT_FLOAT_EQ(result.X, 1.0f);
    EXPECT_FLOAT_EQ(result.Y, 1.0f);
}

TEST(Vector2Test, SmoothStepOutRef)
{
    Vector2 result;
    Vector2::SmoothStep(Vector2::getZeroProperty(), Vector2::getOneProperty(), 0.0f, result);
    EXPECT_FLOAT_EQ(result.X, 0.0f);
    EXPECT_FLOAT_EQ(result.Y, 0.0f);
}

// --- Clamp ---

TEST(Vector2Test, ClampKeepsComponentsInRange)
{
    Vector2 result = Vector2::Clamp(Vector2(-5.0f, 10.0f), Vector2(0.0f, 0.0f), Vector2(5.0f, 5.0f));
    EXPECT_FLOAT_EQ(result.X, 0.0f);
    EXPECT_FLOAT_EQ(result.Y, 5.0f);
}

TEST(Vector2Test, ClampOutRef)
{
    Vector2 result;
    Vector2::Clamp(Vector2(-5.0f, 10.0f), Vector2(0.0f, 0.0f), Vector2(5.0f, 5.0f), result);
    EXPECT_FLOAT_EQ(result.X, 0.0f);
    EXPECT_FLOAT_EQ(result.Y, 5.0f);
}

// --- Min / Max ---

TEST(Vector2Test, MinReturnsComponentWiseMinimum)
{
    Vector2 result = Vector2::Min(Vector2(3.0f, 1.0f), Vector2(1.0f, 4.0f));
    EXPECT_FLOAT_EQ(result.X, 1.0f);
    EXPECT_FLOAT_EQ(result.Y, 1.0f);
}

TEST(Vector2Test, MinOutRef)
{
    Vector2 result;
    Vector2::Min(Vector2(3.0f, 1.0f), Vector2(1.0f, 4.0f), result);
    EXPECT_FLOAT_EQ(result.X, 1.0f);
    EXPECT_FLOAT_EQ(result.Y, 1.0f);
}

TEST(Vector2Test, MaxReturnsComponentWiseMaximum)
{
    Vector2 result = Vector2::Max(Vector2(3.0f, 1.0f), Vector2(1.0f, 4.0f));
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 4.0f);
}

TEST(Vector2Test, MaxOutRef)
{
    Vector2 result;
    Vector2::Max(Vector2(3.0f, 1.0f), Vector2(1.0f, 4.0f), result);
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 4.0f);
}

// --- Reflect ---

TEST(Vector2Test, ReflectAcrossXAxis)
{
    // Incoming: (1,-1), normal: (0,1) → reflected: (1,1)
    Vector2 result = Vector2::Reflect(Vector2(1.0f, -1.0f), Vector2::getUnitYProperty());
    EXPECT_NEAR(result.X, 1.0f, 1e-6f);
    EXPECT_NEAR(result.Y, 1.0f, 1e-6f);
}

TEST(Vector2Test, ReflectOutRef)
{
    Vector2 result;
    Vector2::Reflect(Vector2(1.0f, -1.0f), Vector2::getUnitYProperty(), result);
    EXPECT_NEAR(result.X, 1.0f, 1e-6f);
    EXPECT_NEAR(result.Y, 1.0f, 1e-6f);
}

// --- Barycentric ---

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, BarycentricAmount1OneReturnsV2)
{
    // v1 + 1*(v2-v1) + 0*(v3-v1) = v2
    Vector2 result = Vector2::Barycentric(
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f), 1.0f, 0.0f);
    EXPECT_NEAR(result.X, 1.0f, 1e-6f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-6f);
}

// @review{Robert Vokac;2026-12-15;ok}
TEST(Vector2Test, BarycentricOutRef)
{
    Vector2 result;
    Vector2::Barycentric(
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f), 0.0f, 1.0f, result);
    EXPECT_NEAR(result.X, 0.0f, 1e-6f);
    EXPECT_NEAR(result.Y, 1.0f, 1e-6f);
}

// --- CatmullRom ---

TEST(Vector2Test, CatmullRomAtZeroReturnsV2)
{
    Vector2 result = Vector2::CatmullRom(
        Vector2(-1.0f, 0.0f), Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(2.0f, 0.0f), 0.0f);
    EXPECT_NEAR(result.X, 0.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-5f);
}

TEST(Vector2Test, CatmullRomOutRef)
{
    Vector2 result;
    Vector2::CatmullRom(
        Vector2(-1.0f, 0.0f), Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(2.0f, 0.0f), 0.0f, result);
    EXPECT_NEAR(result.X, 0.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-5f);
}

// --- Hermite ---

TEST(Vector2Test, HermiteAtZeroReturnsV1)
{
    Vector2 result = Vector2::Hermite(
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(2.0f, 0.0f), Vector2(1.0f, 0.0f), 0.0f);
    EXPECT_NEAR(result.X, 0.0f, 1e-6f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-6f);
}

TEST(Vector2Test, HermiteAtOneReturnsV2)
{
    Vector2 result = Vector2::Hermite(
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(2.0f, 0.0f), Vector2(1.0f, 0.0f), 1.0f);
    EXPECT_NEAR(result.X, 2.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-5f);
}

TEST(Vector2Test, HermiteOutRef)
{
    Vector2 result;
    Vector2::Hermite(
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(2.0f, 0.0f), Vector2(1.0f, 0.0f), 0.0f, result);
    EXPECT_NEAR(result.X, 0.0f, 1e-6f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-6f);
}

// --- Transform by Matrix ---

TEST(Vector2Test, TransformByIdentityMatrix)
{
    Vector2 v(3.0f, 4.0f);
    Vector2 result = Vector2::Transform(v, Matrix::getIdentityProperty());
    EXPECT_NEAR(result.X, 3.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 4.0f, 1e-5f);
}

TEST(Vector2Test, TransformByIdentityMatrixOutRef)
{
    Vector2 v(3.0f, 4.0f);
    Vector2 result;
    Vector2::Transform(v, Matrix::getIdentityProperty(), result);
    EXPECT_NEAR(result.X, 3.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 4.0f, 1e-5f);
}

// --- TransformNormal by Matrix ---

TEST(Vector2Test, TransformNormalByIdentityMatrix)
{
    Vector2 n(1.0f, 0.0f);
    Vector2 result = Vector2::TransformNormal(n, Matrix::getIdentityProperty());
    EXPECT_NEAR(result.X, 1.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-5f);
}

TEST(Vector2Test, TransformNormalByIdentityMatrixOutRef)
{
    Vector2 n(1.0f, 0.0f);
    Vector2 result;
    Vector2::TransformNormal(n, Matrix::getIdentityProperty(), result);
    EXPECT_NEAR(result.X, 1.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 0.0f, 1e-5f);
}

// --- Transform by Quaternion ---

TEST(Vector2Test, TransformByIdentityQuaternion)
{
    Vector2 v(3.0f, 4.0f);
    Vector2 result = Vector2::Transform(v, Quaternion::Identity);
    EXPECT_NEAR(result.X, 3.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 4.0f, 1e-5f);
}

TEST(Vector2Test, TransformByIdentityQuaternionOutRef)
{
    Vector2 v(3.0f, 4.0f);
    Vector2 result;
    Vector2::Transform(v, Quaternion::Identity, result);
    EXPECT_NEAR(result.X, 3.0f, 1e-5f);
    EXPECT_NEAR(result.Y, 4.0f, 1e-5f);
}

// --- Operators ---

TEST(Vector2Test, AdditionOperator)
{
    Vector2 result = Vector2(1.0f, 2.0f) + Vector2(3.0f, 4.0f);
    EXPECT_FLOAT_EQ(result.X, 4.0f);
    EXPECT_FLOAT_EQ(result.Y, 6.0f);
}

TEST(Vector2Test, SubtractionOperator)
{
    Vector2 result = Vector2(5.0f, 7.0f) - Vector2(2.0f, 3.0f);
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 4.0f);
}

TEST(Vector2Test, NegationOperator)
{
    Vector2 result = -Vector2(3.0f, -4.0f);
    EXPECT_FLOAT_EQ(result.X, -3.0f);
    EXPECT_FLOAT_EQ(result.Y, 4.0f);
}

TEST(Vector2Test, MultiplicationByScalarOperator)
{
    Vector2 result = Vector2(2.0f, 3.0f) * 3.0f;
    EXPECT_FLOAT_EQ(result.X, 6.0f);
    EXPECT_FLOAT_EQ(result.Y, 9.0f);
}

TEST(Vector2Test, ScalarLeftMultiplicationOperator)
{
    Vector2 result = 3.0f * Vector2(2.0f, 3.0f);
    EXPECT_FLOAT_EQ(result.X, 6.0f);
    EXPECT_FLOAT_EQ(result.Y, 9.0f);
}

TEST(Vector2Test, ComponentWiseMultiplicationOperator)
{
    Vector2 result = Vector2(2.0f, 3.0f) * Vector2(4.0f, 5.0f);
    EXPECT_FLOAT_EQ(result.X, 8.0f);
    EXPECT_FLOAT_EQ(result.Y, 15.0f);
}

TEST(Vector2Test, DivisionByScalarOperator)
{
    Vector2 result = Vector2(6.0f, 9.0f) / 3.0f;
    EXPECT_FLOAT_EQ(result.X, 2.0f);
    EXPECT_FLOAT_EQ(result.Y, 3.0f);
}

TEST(Vector2Test, ComponentWiseDivisionOperator)
{
    Vector2 result = Vector2(6.0f, 9.0f) / Vector2(2.0f, 3.0f);
    EXPECT_FLOAT_EQ(result.X, 3.0f);
    EXPECT_FLOAT_EQ(result.Y, 3.0f);
}

TEST(Vector2Test, EqualityOperator)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(1.0f, 2.0f);
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
}

TEST(Vector2Test, InequalityOperator)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(1.0f, 3.0f);
    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);
}

// C# synthesises `+=` and `-=` from the declared op_Addition/op_Subtraction, so XNA game
// code writes `position += delta`. C++ has to declare them; Vector3 already did, Vector2
// did not, which is what SAMPLE-020's `blocks[i].Position += new Vector2(0, BlockFallSpeed)`
// exposed.

TEST(Vector2Test, CompoundAddMatchesTheBinaryOperator)
{
    Vector2 accumulated(1.0f, 2.0f);
    const Vector2 delta(0.25f, -3.5f);

    accumulated += delta;

    const Vector2 expected = Vector2(1.0f, 2.0f) + delta;
    EXPECT_FLOAT_EQ(accumulated.X, expected.X);
    EXPECT_FLOAT_EQ(accumulated.Y, expected.Y);
}

TEST(Vector2Test, CompoundSubtractMatchesTheBinaryOperator)
{
    Vector2 accumulated(1.0f, 2.0f);
    const Vector2 delta(0.25f, -3.5f);

    accumulated -= delta;

    const Vector2 expected = Vector2(1.0f, 2.0f) - delta;
    EXPECT_FLOAT_EQ(accumulated.X, expected.X);
    EXPECT_FLOAT_EQ(accumulated.Y, expected.Y);
}

TEST(Vector2Test, CompoundOperatorsReturnThisSoTheyChain)
{
    Vector2 value(0.0f, 0.0f);
    const Vector2 one(1.0f, 1.0f);

    (value += one) += one;
    EXPECT_FLOAT_EQ(value.X, 2.0f);
    EXPECT_FLOAT_EQ(value.Y, 2.0f);

    (value -= one) -= one;
    EXPECT_FLOAT_EQ(value.X, 0.0f);
    EXPECT_FLOAT_EQ(value.Y, 0.0f);
}

// C# synthesises `*=` and `/=` from op_Multiply and op_Division, so XNA game code writes
// `direction *= weight` without the type declaring anything. SAMPLE-024's flocking
// behaviors do exactly that.
TEST(Vector2Tests, CompoundMultiplyByVectorMultipliesComponentwise) {
    Vector2 value(3.0f, 4.0f);
    value *= Vector2(2.0f, 0.5f);
    EXPECT_FLOAT_EQ(value.X, 6.0f);
    EXPECT_FLOAT_EQ(value.Y, 2.0f);
}

TEST(Vector2Tests, CompoundMultiplyByScalarScalesBothComponents) {
    Vector2 value(3.0f, -4.0f);
    value *= 2.5f;
    EXPECT_FLOAT_EQ(value.X, 7.5f);
    EXPECT_FLOAT_EQ(value.Y, -10.0f);
}

TEST(Vector2Tests, CompoundDivideByVectorDividesComponentwise) {
    Vector2 value(6.0f, 2.0f);
    value /= Vector2(2.0f, 0.5f);
    EXPECT_FLOAT_EQ(value.X, 3.0f);
    EXPECT_FLOAT_EQ(value.Y, 4.0f);
}

TEST(Vector2Tests, CompoundDivideByScalarScalesBothComponents) {
    Vector2 value(7.5f, -10.0f);
    value /= 2.5f;
    EXPECT_FLOAT_EQ(value.X, 3.0f);
    EXPECT_FLOAT_EQ(value.Y, -4.0f);
}

TEST(Vector2Tests, CompoundOperatorsAgreeWithTheirBinaryForms) {
    const Vector2 a(1.5f, -2.5f);
    const Vector2 b(2.0f, 4.0f);

    Vector2 mul = a; mul *= b;
    EXPECT_FLOAT_EQ(mul.X, (a * b).X);
    EXPECT_FLOAT_EQ(mul.Y, (a * b).Y);

    Vector2 div = a; div /= b;
    EXPECT_FLOAT_EQ(div.X, (a / b).X);
    EXPECT_FLOAT_EQ(div.Y, (a / b).Y);

    Vector2 scaled = a; scaled *= 3.0f;
    EXPECT_FLOAT_EQ(scaled.X, (a * 3.0f).X);
    EXPECT_FLOAT_EQ(scaled.Y, (a * 3.0f).Y);
}

TEST(Vector2Tests, CompoundOperatorsReturnAReferenceToThis) {
    Vector2 value(1.0f, 1.0f);
    EXPECT_EQ(&(value *= 2.0f), &value);
    EXPECT_EQ(&(value /= 2.0f), &value);
    EXPECT_EQ(&(value *= Vector2(1.0f, 1.0f)), &value);
    EXPECT_EQ(&(value /= Vector2(1.0f, 1.0f)), &value);
}

// MTH-CONF-003: literal arithmetic/IEEE witnesses, independent of overload agreement.
TEST(Vector2EdgeReferenceTest, DivisionPreservesSignedZeroAndClassifiesInvalidQuotients)
{
    const Vector2 value(0.0f, -0.0f), divisor(-2.0f, 2.0f);
    Vector2 componentOut, scalarOut;
    Vector2::Divide(value, divisor, componentOut);
    Vector2::Divide(value, 2.0f, scalarOut);
    for (const Vector2 result : {Vector2::Divide(value, divisor), componentOut, value / divisor})
    {
        EXPECT_EQ(result.X, 0.0f);
        EXPECT_EQ(result.Y, 0.0f);
        EXPECT_TRUE(std::signbit(result.X));
        EXPECT_TRUE(std::signbit(result.Y));
    }
    for (const Vector2 result : {Vector2::Divide(value, 2.0f), scalarOut, value / 2.0f})
    {
        EXPECT_EQ(result.X, 0.0f);
        EXPECT_EQ(result.Y, 0.0f);
        EXPECT_FALSE(std::signbit(result.X));
        EXPECT_TRUE(std::signbit(result.Y));
    }
    const Vector2 invalid = Vector2::Divide(Vector2(0, 1), Vector2(0, -0.0f));
    EXPECT_TRUE(std::isnan(invalid.X));
    EXPECT_TRUE(std::isinf(invalid.Y));
    EXPECT_TRUE(std::signbit(invalid.Y));
}

TEST(Vector2EdgeReferenceTest, DivisionAndClampHaveIndependentExactResults)
{
    const Vector2 value(-8, 9), divisor(2, -3), low(-2, -2), high(2, 2);
    Vector2 result;
    EXPECT_EQ(Vector2::Divide(value, divisor), Vector2(-4, -3));
    Vector2::Divide(value, divisor, result);
    EXPECT_EQ(result, Vector2(-4, -3));
    EXPECT_EQ(value / divisor, Vector2(-4, -3));
    EXPECT_EQ(Vector2::Divide(value, 2), Vector2(-4, 4.5f));
    Vector2::Divide(value, 2, result);
    EXPECT_EQ(result, Vector2(-4, 4.5f));
    EXPECT_EQ(value / 2, Vector2(-4, 4.5f));
    EXPECT_EQ(Vector2::Clamp(value, low, high), Vector2(-2, 2));
    Vector2::Clamp(value, low, high, result);
    EXPECT_EQ(result, Vector2(-2, 2));
    EXPECT_EQ(Vector2::Clamp(value, high, low), Vector2(2, 2));
    Vector2::Clamp(value, high, low, result);
    EXPECT_EQ(result, Vector2(2, 2));
}

TEST(Vector2EdgeReferenceTest, ZeroNormalizationProducesNaNInEveryOverload)
{
    Vector2 instance = Vector2::getZeroProperty(), output;
    instance.Normalize();
    Vector2::Normalize(Vector2::getZeroProperty(), output);
    for (const Vector2 result : {Vector2::Normalize(Vector2::getZeroProperty()), output, instance})
    {
        EXPECT_TRUE(std::isnan(result.X));
        EXPECT_TRUE(std::isnan(result.Y));
    }
}

TEST(Vector2EdgeReferenceTest, LargeAndTinyAxisRetainMeasuredXnaMagnitude)
{
    // XNA's wide intermediates avoid FNA/net8's squared-length overflow/underflow.
    for (float magnitude : {1e20f, 1e-30f})
    {
        Vector2 value(magnitude, 0), output;
        EXPECT_EQ(value.Length(), magnitude);
        EXPECT_EQ(Vector2::Normalize(value), Vector2::getUnitXProperty());
        Vector2::Normalize(value, output);
        EXPECT_EQ(output, Vector2::getUnitXProperty());
        value.Normalize();
        EXPECT_EQ(value, Vector2::getUnitXProperty());
    }
}

TEST(Vector2EdgeReferenceTest, EqualityHashAndShortDecimalFormatHaveExplicitExpectations)
{
    const Vector2 value(1.5f, -2.25f), equal(1.5f, -2.25f), unequal(1.5f, 2.25f);
    EXPECT_EQ(value.ToString(), "{X:1.5 Y:-2.25}");
    EXPECT_TRUE(value.Equals(equal));
    EXPECT_TRUE(value == equal);
    EXPECT_FALSE(value != equal);
    EXPECT_FALSE(value.Equals(unequal));
    EXPECT_FALSE(value == unequal);
    EXPECT_TRUE(value != unequal);
    EXPECT_EQ(value.GetHashCode(), equal.GetHashCode());
    EXPECT_EQ(Vector2(-0.0f, 0).GetHashCode(), Vector2::getZeroProperty().GetHashCode());
    EXPECT_TRUE(Vector2(-0.0f, 0).Equals(Vector2::getZeroProperty()));
}
