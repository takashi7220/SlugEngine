// tests/test_Quaternion.cpp
#include <gtest/gtest.h>
#include <cmath>
#include "math/TypeConcept.hpp"
#include "math/Vector3.hpp"
#include "math/Vector4.hpp"
#include "math/Matrix3x3.hpp"
#include "math/Matrix4x4.hpp"
#include "math/Quaternion.hpp"

using namespace slug::math;

namespace
{

// 角度の近似比較（ラップ考慮せず、テスト角は小～中角に限定）
inline bool NearlyEqual(ValueType a, ValueType b, ValueType eps = static_cast<ValueType>(1e-5))
{
    return std::fabs(a - b) <= eps;
}

inline ::testing::AssertionResult Vec4Near(const Vector4& a, const Vector4& b, ValueType eps = static_cast<ValueType>(1e-5))
{
    if (!NearlyEqual(a.x, b.x, eps)) return ::testing::AssertionFailure() << "x expected " << b.x << " got " << a.x;
    if (!NearlyEqual(a.y, b.y, eps)) return ::testing::AssertionFailure() << "y expected " << b.y << " got " << a.y;
    if (!NearlyEqual(a.z, b.z, eps)) return ::testing::AssertionFailure() << "z expected " << b.z << " got " << a.z;
    if (!NearlyEqual(a.w, b.w, eps)) return ::testing::AssertionFailure() << "w expected " << b.w << " got " << a.w;
    return ::testing::AssertionSuccess();
}

inline ::testing::AssertionResult Vec3Near(const Vector3& a, const Vector3& b, ValueType eps = static_cast<ValueType>(1e-5))
{
    if (!NearlyEqual(a.x, b.x, eps)) return ::testing::AssertionFailure() << "x expected " << b.x << " got " << a.x;
    if (!NearlyEqual(a.y, b.y, eps)) return ::testing::AssertionFailure() << "y expected " << b.y << " got " << a.y;
    if (!NearlyEqual(a.z, b.z, eps)) return ::testing::AssertionFailure() << "z expected " << b.z << " got " << a.z;
    return ::testing::AssertionSuccess();
}

// 単位純虚四元数（i, j, k, w=0）ヘルパ
Quaternion Qi()
{
    return Quaternion(1, 0, 0, 0);
}
Quaternion Qj()
{
    return Quaternion(0, 1, 0, 0);
}
Quaternion Qk()
{
    return Quaternion(0, 0, 1, 0);
}

} // namespace

// -------------------- 基本コンストラクタ/代入 --------------------

TEST(Quaternion, DefaultCtorIsIdentityRotation)
{
    Quaternion q;
    EXPECT_TRUE(Vec4Near(q.GetVector4(), Vector4(0, 0, 0, 1)));
}

TEST(Quaternion, InitializerListCtor)
{
    Quaternion q { 1,2,3,4 };
    EXPECT_TRUE(Vec4Near(q.GetVector4(), Vector4(1, 2, 3, 4)));
}

TEST(Quaternion, AssignFromVector4)
{
    Vector4 v { 0.1f, -0.2f, 0.3f, 0.9f };
    Quaternion q;
    q = v;
    EXPECT_TRUE(Vec4Near(q.GetVector4(), v));
}

// -------------------- ハミルトン積の性質 --------------------

TEST(Quaternion, HamiltonProduct_UnitPures)
{
    // i*j = k, j*k = i, k*i = j
    auto i = Qi(), j = Qj(), k = Qk();
    auto ij = i * j;  EXPECT_TRUE(Vec4Near(ij.GetVector4(), Vector4(0, 0, 1, 0))); // k
    auto jk = j * k;  EXPECT_TRUE(Vec4Near(jk.GetVector4(), Vector4(1, 0, 0, 0))); // i
    auto ki = k * i;  EXPECT_TRUE(Vec4Near(ki.GetVector4(), Vector4(0, 1, 0, 0))); // j

    // 反可換性: j*i = -k
    auto ji = j * i;
    EXPECT_TRUE(Vec4Near(ji.GetVector4(), Vector4(0, 0, -1, 0)));
}

// -------------------- オイラー角 Set*/Get* --------------------

TEST(Quaternion, SetGetEulerX)
{
    ValueType ax = static_cast<ValueType>(30.0f); // ~17.2°
    Quaternion q; q.SetEulerX(ax);
    EXPECT_TRUE(NearlyEqual(q.GetEulerX(), ax, static_cast<ValueType>(1e-5)));
    EXPECT_TRUE(NearlyEqual(q.GetEulerY(), static_cast<ValueType>(0)));
    EXPECT_TRUE(NearlyEqual(q.GetEulerZ(), static_cast<ValueType>(0)));
}

TEST(Quaternion, SetGetEulerY)
{
    ValueType ay = static_cast<ValueType>(-25.0f);
    Quaternion q; q.SetEulerY(ay);
    EXPECT_TRUE(NearlyEqual(q.GetEulerX(), static_cast<ValueType>(0)));
    EXPECT_TRUE(NearlyEqual(q.GetEulerY(), ay, static_cast<ValueType>(1e-5)));
    EXPECT_TRUE(NearlyEqual(q.GetEulerZ(), static_cast<ValueType>(0)));
}

TEST(Quaternion, SetGetEulerZ)
{
    ValueType az = static_cast<ValueType>(50.0f);
    Quaternion q; q.SetEulerZ(az);
    EXPECT_TRUE(NearlyEqual(q.GetEulerX(), static_cast<ValueType>(0)));
    EXPECT_TRUE(NearlyEqual(q.GetEulerY(), static_cast<ValueType>(0)));
    EXPECT_TRUE(NearlyEqual(q.GetEulerZ(), az, static_cast<ValueType>(1e-5)));
}

TEST(Quaternion, SetGetEulerXYZ)
{
    Vector3 e { static_cast<ValueType>(20.0f), static_cast<ValueType>(-10.0f), static_cast<ValueType>(30.0f) };
    Quaternion q; q.SetEulerXYZ(e);
    auto r = q.GetEulerXYZ();
    EXPECT_TRUE(Vec3Near(r, e, static_cast<ValueType>(1e-5)));
}

TEST(Quaternion, AddEulerXyzAccumulates)
{
    Quaternion q;
    q.SetEulerXYZ(Vector3(10.0f, -20.0f, 30.0f));
    q.AddEulerXYZ(Vector3(5.0f, 10.0f, -5.0f));
    auto r = q.GetEulerXYZ();
    EXPECT_TRUE(Vec3Near(r, Vector3(15.0f, -10.0f, 25.0f), static_cast<ValueType>(2e-5)));
}

TEST(Quaternion, AddEulerIndividualAxes)
{
    Quaternion q;
    q.SetEulerX(10.0f);
    q.SetEulerY(-20.0f);
    q.SetEulerZ(30.0f);

    q.AddEulerX(5.0f);
    q.AddEulerY(10.0f);
    q.AddEulerZ(-5.0f);
    EXPECT_TRUE(Vec3Near(q.GetEulerXYZ(), Vector3(15.0f, -10.0f, 25.0f), static_cast<ValueType>(2e-5)));
}

// -------------------- 軸角 --------------------

TEST(Quaternion, SetRotation_AxisAngle_Z)
{
    // z 軸、角度 θ の回転
    ValueType theta = static_cast<ValueType>(60.0f);
    ValueType half = Deg2Rad(theta) * static_cast<ValueType>(0.5);
    ValueType s = slug::math::Sin(half);
    ValueType c = slug::math::Cos(half);

    Quaternion q; q.SetRotation(Vector3(0, 0, 1), theta);
    EXPECT_TRUE(Vec4Near(q.GetVector4(), Vector4(0, 0, s, c), static_cast<ValueType>(1e-6)));
}

TEST(Quaternion, SetRotation_NonUnitAxis_NormalizesBeforeRotation)
{
    // 軸 (0, 0, 2) は単位ベクトルではないが、(0, 0, 1) と同じ回転になるべき
    Quaternion q1, q2;
    q1.SetRotation(Vector3(0.0f, 0.0f, 1.0f), 90.0f);
    q2.SetRotation(Vector3(0.0f, 0.0f, 2.0f), 90.0f);
    EXPECT_TRUE(Vec4Near(q1.GetVector4(), q2.GetVector4(), static_cast<ValueType>(1e-5)));
}

TEST(Quaternion, SetRotation_NonUnitAxis_RotatesVectorCorrectly)
{
    // 軸 (0, 0, 2) で 90° 回転した四元数が (1, 0, 0) を (0, 1, 0) に変換する
    Quaternion q;
    q.SetRotation(Vector3(0.0f, 0.0f, 2.0f), 90.0f);
    Vector3 rotated = q * Vector3(1.0f, 0.0f, 0.0f);
    EXPECT_TRUE(Vec3Near(rotated, Vector3(0.0f, 1.0f, 0.0f), static_cast<ValueType>(1e-5)));
}

// -------------------- ラジアン指定（degree=false）--------------------

TEST(Quaternion, SetEulerXYZ_Radian)
{
    const ValueType half = static_cast<ValueType>(SLUG_F32_PI) / 4.0f; // π/2 の半角
    Quaternion q;
    q.SetEulerXYZ(Vector3(0.0f, 0.0f, static_cast<ValueType>(SLUG_F32_PI) / 2.0f), false);
    EXPECT_TRUE(Vec4Near(
        q.GetVector4(), Vector4(0, 0, slug::math::Sin(half), slug::math::Cos(half)), static_cast<ValueType>(1e-5)));
}

TEST(Quaternion, SetEulerX_Radian)
{
    const ValueType angle = static_cast<ValueType>(SLUG_F32_PI) / 3.0f; // 60°
    Quaternion q;
    q.SetEulerX(angle, false);
    EXPECT_TRUE(NearlyEqual(q.GetEulerX(false), angle, static_cast<ValueType>(1e-5)));
}

TEST(Quaternion, SetEulerY_Radian)
{
    const ValueType angle = static_cast<ValueType>(SLUG_F32_PI) / 6.0f; // 30°
    Quaternion q;
    q.SetEulerY(angle, false);
    EXPECT_TRUE(NearlyEqual(q.GetEulerY(false), angle, static_cast<ValueType>(1e-5)));
}

TEST(Quaternion, SetEulerZ_Radian)
{
    const ValueType angle = static_cast<ValueType>(SLUG_F32_PI) / 4.0f; // 45°
    Quaternion q;
    q.SetEulerZ(angle, false);
    EXPECT_TRUE(NearlyEqual(q.GetEulerZ(false), angle, static_cast<ValueType>(1e-5)));
}

TEST(Quaternion, AddEulerXYZ_Radian)
{
    const ValueType step = static_cast<ValueType>(SLUG_F32_PI) / 6.0f; // 30°
    Quaternion q;
    q.SetEulerXYZ(Vector3(step, 0.0f, 0.0f), false);
    q.AddEulerXYZ(Vector3(step, 0.0f, 0.0f), false);
    EXPECT_TRUE(NearlyEqual(q.GetEulerX(false), step * 2.0f, static_cast<ValueType>(2e-5)));
}

TEST(Quaternion, AddEulerX_Radian)
{
    const ValueType step = static_cast<ValueType>(SLUG_F32_PI) / 6.0f;
    Quaternion q;
    q.SetEulerX(step, false);
    q.AddEulerX(step, false);
    EXPECT_TRUE(NearlyEqual(q.GetEulerX(false), step * 2.0f, static_cast<ValueType>(2e-5)));
}

TEST(Quaternion, AddEulerY_Radian)
{
    const ValueType step = static_cast<ValueType>(SLUG_F32_PI) / 6.0f;
    Quaternion q;
    q.SetEulerY(step, false);
    q.AddEulerY(step, false);
    EXPECT_TRUE(NearlyEqual(q.GetEulerY(false), step * 2.0f, static_cast<ValueType>(2e-5)));
}

TEST(Quaternion, AddEulerZ_Radian)
{
    const ValueType step = static_cast<ValueType>(SLUG_F32_PI) / 6.0f;
    Quaternion q;
    q.SetEulerZ(step, false);
    q.AddEulerZ(step, false);
    EXPECT_TRUE(NearlyEqual(q.GetEulerZ(false), step * 2.0f, static_cast<ValueType>(2e-5)));
}

// -------------------- GetEulerY ジンバルロック境界 --------------------

TEST(Quaternion, GetEulerY_At90Degrees_NoNaN)
{
    // v0 = 2*(w*y - z*x) = 2*(0.70710685*0.70710685) = 1.00000012... > 1.0
    // 修正前は asin(v0) が NaN を返していた
    Quaternion q(0.0f, 0.70710685f, 0.0f, 0.70710685f);
    ValueType y = q.GetEulerY();
    EXPECT_FALSE(std::isnan(y));
    EXPECT_TRUE(NearlyEqual(y, static_cast<ValueType>(90.0f), static_cast<ValueType>(1e-3f)));
}

TEST(Quaternion, GetEulerY_At_Neg90Degrees_NoNaN)
{
    Quaternion q(0.0f, -0.70710685f, 0.0f, 0.70710685f);
    ValueType y = q.GetEulerY();
    EXPECT_FALSE(std::isnan(y));
    EXPECT_TRUE(NearlyEqual(y, static_cast<ValueType>(-90.0f), static_cast<ValueType>(1e-3f)));
}

TEST(Quaternion, GetEulerY_Near90Degrees)
{
    // 89° — ジンバルロック境界の手前。通常の asin 経路を通る
    Quaternion q;
    q.SetEulerY(static_cast<ValueType>(89.0f));
    ValueType y = q.GetEulerY();
    EXPECT_FALSE(std::isnan(y));
    EXPECT_TRUE(NearlyEqual(y, static_cast<ValueType>(89.0f), static_cast<ValueType>(1e-4f)));
}

TEST(Quaternion, GetEulerXYZ_GimbalLock_Y90_XZConvention)
{
    // Y=90° のジンバルロック時: X に回転を集約し Z=0 にする
    Quaternion q(0.0f, 0.70710685f, 0.0f, 0.70710685f);
    Vector3 euler = q.GetEulerXYZ();
    EXPECT_FALSE(std::isnan(euler.x));
    EXPECT_FALSE(std::isnan(euler.y));
    EXPECT_FALSE(std::isnan(euler.z));
    EXPECT_TRUE(NearlyEqual(euler.y, static_cast<ValueType>(90.0f), static_cast<ValueType>(1e-3f)));
    EXPECT_TRUE(NearlyEqual(euler.z, static_cast<ValueType>(0.0f), static_cast<ValueType>(1e-5f)));
}

// -------------------- 行列化 --------------------

TEST(Quaternion, GetMatrix3x3_RotatesVector)
{
    Quaternion q;
    q.SetEulerZ(static_cast<ValueType>(SLUG_F32_PI) / 2, false); // 90° Z回転
    auto M = q.GetMatrix3x3();
    Vector3 x { 1,0,0 };
    auto r = M * x; // 期待： (0,1,0)
    EXPECT_TRUE(Vec3Near(r, Vector3(0, 1, 0), static_cast<ValueType>(1e-4)));
}

TEST(Quaternion, GetMatrix4x4_RotatesVector)
{
    Quaternion q;
    q.SetEulerY(static_cast<ValueType>(SLUG_F32_PI) / 2, false); // 90° Y回転
    auto M = q.GetMatrix4x4();
    Vector4 z { 0,0,1,1 };
    auto r = M * z; // 期待： (1,0,0,1)
    EXPECT_TRUE(Vec4Near(r, Vector4(1, 0, 0, 1), static_cast<ValueType>(1e-4)));
}

// -------------------- FromMatrix 往復テスト --------------------

namespace
{

// q と -q は同じ回転を表すため、どちらかに一致すれば正しい
inline ::testing::AssertionResult QuatNearUpToSign(
    const Quaternion& actual, const Quaternion& expected, ValueType eps = static_cast<ValueType>(1e-4))
{
    auto pos = Vec4Near(actual.GetVector4(), expected.GetVector4(), eps);
    if (pos) return pos;
    Vector4 neg(-expected.x, -expected.y, -expected.z, -expected.w);
    return Vec4Near(actual.GetVector4(), neg, eps);
}

} // namespace

// 分岐1: trace > 0 ― 一般の小角回転（20, -10, 30）
TEST(Quaternion, FromMatrix_RoundTrip_TraceBranch)
{
    Quaternion q;
    q.SetEulerXYZ(Vector3(20.0f, -10.0f, 30.0f));
    const Quaternion result = Quaternion::FromMatrix(q.GetMatrix4x4());
    EXPECT_TRUE(QuatNearUpToSign(result, q));
}

// 分岐2: R00 最大 ― X 軸 180° 回転 (q.x が最大)
TEST(Quaternion, FromMatrix_RoundTrip_X180Branch)
{
    Quaternion q(1.0f, 0.0f, 0.0f, 0.0f); // 180° around X
    const Quaternion result = Quaternion::FromMatrix(q.GetMatrix4x4());
    EXPECT_TRUE(QuatNearUpToSign(result, q));
}

// 分岐3: R11 最大 ― Y 軸 180° 回転 (q.y が最大)
TEST(Quaternion, FromMatrix_RoundTrip_Y180Branch)
{
    Quaternion q(0.0f, 1.0f, 0.0f, 0.0f); // 180° around Y
    const Quaternion result = Quaternion::FromMatrix(q.GetMatrix4x4());
    EXPECT_TRUE(QuatNearUpToSign(result, q));
}

// 分岐4: R22 最大 ― Z 軸 180° 回転 (q.z が最大)
TEST(Quaternion, FromMatrix_RoundTrip_Z180Branch)
{
    Quaternion q(0.0f, 0.0f, 1.0f, 0.0f); // 180° around Z
    const Quaternion result = Quaternion::FromMatrix(q.GetMatrix4x4());
    EXPECT_TRUE(QuatNearUpToSign(result, q));
}

// 拡縮を含む行列でも正しく回転を取り出せる
TEST(Quaternion, FromMatrix_WithUniformScale)
{
    Quaternion q;
    q.SetEulerXYZ(Vector3(20.0f, -10.0f, 30.0f));
    // 一様な2倍の拡縮
    const Matrix4x4 scaled = q.GetMatrix4x4() * 2.0f;
    const Quaternion result = Quaternion::FromMatrix(scaled);
    EXPECT_TRUE(QuatNearUpToSign(result, q));
}
