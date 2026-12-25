#include "core/color/Spectrum.hpp"
#include <gtest/gtest.h>

using namespace slug::core;

namespace
{

TEST(SpectrumTest, ScalarAdditionAddsValues)
{
    Spectrum s;
    s.data[0] = 1.0f;
    s.data[1] = 0.0f;

    Spectrum result = s + 2.0f;

    EXPECT_FLOAT_EQ(result.data[0], 3.0f);
    EXPECT_FLOAT_EQ(result.data[1], 2.0f);
}

TEST(SpectrumTest, ScalarSubtractionSubtractsValues)
{
    Spectrum s;
    s.data[0] = 5.0f;
    s.data[1] = 3.0f;

    Spectrum result = s - 2.0f;

    EXPECT_FLOAT_EQ(result.data[0], 3.0f);
    EXPECT_FLOAT_EQ(result.data[1], 1.0f);
}

TEST(SpectrumTest, ScalarMultiplicationMultipliesValues)
{
    Spectrum s;
    s.data[0] = 2.0f;
    s.data[1] = 3.0f;

    Spectrum result = s * 4.0f;

    EXPECT_FLOAT_EQ(result.data[0], 8.0f);
    EXPECT_FLOAT_EQ(result.data[1], 12.0f);
}

TEST(SpectrumTest, ScalarDivisionDividesValues)
{
    Spectrum s;
    s.data[0] = 8.0f;
    s.data[1] = 4.0f;

    Spectrum result = s / 2.0f;

    EXPECT_FLOAT_EQ(result.data[0], 4.0f);
    EXPECT_FLOAT_EQ(result.data[1], 2.0f);
}

TEST(SpectrumTest, SpectrumAdditionAddsElementwise)
{
    Spectrum a;
    Spectrum b;
    a.data[0] = 1.0f;
    b.data[0] = 2.0f;

    Spectrum result = a + b;

    EXPECT_FLOAT_EQ(result.data[0], 3.0f);
}

TEST(SpectrumTest, SpectrumSubtractionSubtractsElementwise)
{
    Spectrum a;
    Spectrum b;
    a.data[0] = 5.0f;
    b.data[0] = 3.0f;

    Spectrum result = a - b;

    EXPECT_FLOAT_EQ(result.data[0], 2.0f);
}

TEST(SpectrumTest, CompoundScalarAdditionAddsInPlace)
{
    Spectrum s;
    s.data[0] = 1.0f;
    s += 2.0f;

    EXPECT_FLOAT_EQ(s.data[0], 3.0f);
}

} // namespace
