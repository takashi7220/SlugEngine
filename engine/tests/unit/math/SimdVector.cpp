#include <gtest/gtest.h>
#include <type_traits>

#include "math/simd/SimdVector.hpp"
#include "math/simd/SimdMatrix.hpp"

namespace
{
constexpr float kEpsilon = 1.0e-5f;
}

// SimdVector が __m128 の別名でないことをコンパイル時に確認する
// （__m128 は SSE プラットフォームでのみ定義されるため #if で囲む）
#if defined(SLUG_SIMD_SSE)
static_assert(!std::is_same_v<slug::math::SimdVector, __m128>, "SimdVector must not be a type alias for __m128");
#endif

TEST(SimdVectorTest, Alignment)
{
    EXPECT_EQ(alignof(slug::math::SimdVector), 16u);
    EXPECT_EQ(sizeof(slug::math::SimdVector), 16u);
}

TEST(SimdVectorTest, ZeroReturnsAllZeros)
{
    slug::math::SimdVector v = slug::math::simd_vector::Zero();

    EXPECT_FLOAT_EQ(slug::math::simd_vector::GetX(v), 0.0f);
    EXPECT_FLOAT_EQ(slug::math::simd_vector::GetY(v), 0.0f);
    EXPECT_FLOAT_EQ(slug::math::simd_vector::GetZ(v), 0.0f);
    EXPECT_FLOAT_EQ(slug::math::simd_vector::GetW(v), 0.0f);
}

TEST(SimdVectorTest, LoadAndStoreRoundTrip)
{
    const float src[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
    slug::math::SimdVector v;
    slug::math::simd_vector::Load(v, src, 4);

    float dst[4] = {};
    slug::math::simd_vector::Store(v, dst, 4);

    EXPECT_NEAR(dst[0], 1.0f, kEpsilon);
    EXPECT_NEAR(dst[1], 2.0f, kEpsilon);
    EXPECT_NEAR(dst[2], 3.0f, kEpsilon);
    EXPECT_NEAR(dst[3], 4.0f, kEpsilon);
}

TEST(SimdVectorTest, LoadPartialFillsZero)
{
    const float src[2] = { 5.0f, 6.0f };
    slug::math::SimdVector v;
    slug::math::simd_vector::Load(v, src, 2);

    EXPECT_NEAR(slug::math::simd_vector::GetX(v), 5.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetY(v), 6.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetZ(v), 0.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetW(v), 0.0f, kEpsilon);
}

TEST(SimdVectorTest, EqualReturnsTrueForSameValues)
{
    slug::math::SimdVector a, b;
    const float data[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
    slug::math::simd_vector::Load(a, data, 4);
    slug::math::simd_vector::Load(b, data, 4);

    EXPECT_TRUE(slug::math::simd_vector::Equal(a, b));
}

TEST(SimdVectorTest, EqualReturnsFalseForDifferentValues)
{
    const float d0[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
    const float d1[4] = { 1.0f, 2.0f, 3.0f, 5.0f };
    slug::math::SimdVector a, b;
    slug::math::simd_vector::Load(a, d0, 4);
    slug::math::simd_vector::Load(b, d1, 4);

    EXPECT_FALSE(slug::math::simd_vector::Equal(a, b));
}

TEST(SimdVectorTest, AddScalar)
{
    const float src[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
    slug::math::SimdVector v;
    slug::math::simd_vector::Load(v, src, 4);

    slug::math::SimdVector r = slug::math::simd_vector::Add(v, 10.0f);

    EXPECT_NEAR(slug::math::simd_vector::GetX(r), 11.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetY(r), 12.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetZ(r), 13.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetW(r), 14.0f, kEpsilon);
}

TEST(SimdVectorTest, MulVector)
{
    const float d0[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
    const float d1[4] = { 2.0f, 3.0f, 4.0f, 5.0f };
    slug::math::SimdVector a, b;
    slug::math::simd_vector::Load(a, d0, 4);
    slug::math::simd_vector::Load(b, d1, 4);

    slug::math::SimdVector r = slug::math::simd_vector::Mul(a, b);

    EXPECT_NEAR(slug::math::simd_vector::GetX(r), 2.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetY(r), 6.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetZ(r), 12.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetW(r), 20.0f, kEpsilon);
}

TEST(SimdVectorTest, DotProduct)
{
    const float d0[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
    const float d1[4] = { 10.0f, 20.0f, 30.0f, 40.0f };
    slug::math::SimdVector a, b;
    slug::math::simd_vector::Load(a, d0, 4);
    slug::math::simd_vector::Load(b, d1, 4);

    // 1*10 + 2*20 + 3*30 + 4*40 = 300
    EXPECT_NEAR(slug::math::simd_vector::Dot(a, b), 300.0f, kEpsilon);
}

TEST(SimdVectorTest, NormalizeResultIsUnitLength)
{
    const float src[4] = { 1.0f, 2.0f, 2.0f, 4.0f };
    slug::math::SimdVector v;
    slug::math::simd_vector::Load(v, src, 4);

    slug::math::SimdVector n = slug::math::simd_vector::Normalize(v);

    EXPECT_NEAR(slug::math::simd_vector::Length(n), 1.0f, kEpsilon);
}

TEST(SimdVectorTest, CrossProductXYAxes)
{
    const float xAxis[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
    const float yAxis[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
    slug::math::SimdVector x, y;
    slug::math::simd_vector::Load(x, xAxis, 4);
    slug::math::simd_vector::Load(y, yAxis, 4);

    slug::math::SimdVector r = slug::math::simd_vector::Cross(x, y);

    // X x Y = Z
    EXPECT_NEAR(slug::math::simd_vector::GetX(r), 0.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetY(r), 0.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetZ(r), 1.0f, kEpsilon);
    EXPECT_NEAR(slug::math::simd_vector::GetW(r), 0.0f, kEpsilon);
}

TEST(SimdMatrixTest, StandaloneIncludeCompiles)
{
    // SimdMatrix.hpp が Math.hpp なしで使える（インクルード順に依存しない）ことを
    // simd_matrix::Zero() を直接呼んで確認する
    slug::math::SimdMatrix m = slug::math::simd_matrix::Zero();
    EXPECT_TRUE(slug::math::simd_matrix::Equal(m, slug::math::simd_matrix::Zero()));
}

TEST(SimdMatrixTest, IdentityMultipliedByZeroIsZero)
{
    slug::math::SimdMatrix I = slug::math::simd_matrix::Identity();
    slug::math::SimdMatrix Z = slug::math::simd_matrix::Zero();
    slug::math::SimdMatrix r = slug::math::simd_matrix::Mul(I, Z);

    EXPECT_TRUE(slug::math::simd_matrix::Equal(r, Z));
}
