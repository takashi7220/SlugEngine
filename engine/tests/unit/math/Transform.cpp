#include <gtest/gtest.h>
#include "math/Transform.hpp"
#include "math/Vector3.hpp"
#include "math/Vector4.hpp"
#include "math/Matrix4x4.hpp"

using slug::math::Transform;
using slug::math::Vector3;
using slug::math::Vector4;
using slug::math::Matrix4x4;
using slug::math::ValueType;

static void ExpectVec3Near(const Vector3& a, const Vector3& b, double eps = 1e-5)
{
    EXPECT_NEAR(a.x, b.x, eps);
    EXPECT_NEAR(a.y, b.y, eps);
    EXPECT_NEAR(a.z, b.z, eps);
}

TEST(Transform, DefaultScaleIsOne)
{
    Transform t;
    ExpectVec3Near(t.scale, Vector3(1.0f, 1.0f, 1.0f));
}

TEST(Transform, ToTranslateMatrixAppliesTranslation)
{
    const Matrix4x4 m = Transform::ToTranslateMatrix(Vector3(1.0f, 2.0f, 3.0f));
    const Vector4 result = m * Vector4(0.0f, 0.0f, 0.0f, 1.0f);
    EXPECT_NEAR(result.x, 1.0f, 1e-5f);
    EXPECT_NEAR(result.y, 2.0f, 1e-5f);
    EXPECT_NEAR(result.z, 3.0f, 1e-5f);
    EXPECT_NEAR(result.w, 1.0f, 1e-5f);
}

TEST(Transform, ToTranslateMatrixDoesNotScaleOrigin)
{
    const Matrix4x4 m = Transform::ToTranslateMatrix(Vector3(5.0f, 6.0f, 7.0f));
    const Vector4 result = m * Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    EXPECT_NEAR(result.x, 6.0f, 1e-5f);
    EXPECT_NEAR(result.y, 7.0f, 1e-5f);
    EXPECT_NEAR(result.z, 8.0f, 1e-5f);
}

TEST(Transform, ToScaleMatrixScalesAxesIndependently)
{
    const Matrix4x4 m = Transform::ToScaleMatrix(Vector3(1.0f, 2.0f, 3.0f));
    const Vector4 result = m * Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    EXPECT_NEAR(result.x, 1.0f, 1e-5f);
    EXPECT_NEAR(result.y, 2.0f, 1e-5f);
    EXPECT_NEAR(result.z, 3.0f, 1e-5f);
    EXPECT_NEAR(result.w, 1.0f, 1e-5f);
}

TEST(Transform, GetTranslateReadsCorrectColumn)
{
    const Matrix4x4 m = Transform::ToTranslateMatrix(Vector3(1.0f, 2.0f, 3.0f));
    const Vector3 t = m.GetTranslate();
    ExpectVec3Near(t, Vector3(1.0f, 2.0f, 3.0f));
}

TEST(Transform, GetWorldPositionWithIdentityParent)
{
    Transform t;
    t.position = Vector3(1.0f, 2.0f, 3.0f);
    const Vector3 wp = t.GetWorldPosition(Matrix4x4::Identity());
    ExpectVec3Near(wp, Vector3(1.0f, 2.0f, 3.0f));
}
