#pragma once


#include "math/Vector3.hpp"
#include "math/Vector4.hpp"
#include "math/Matrix3x3.hpp"
#include "math/Matrix4x4.hpp"
#include "math/simd/SimdVector.hpp"

namespace slug::math
{

struct Quaternion
{
    union
    {
        struct
        {
            ValueType x;
            ValueType y;
            ValueType z;
            ValueType w;
        };
        SimdVector value;
    };

    Quaternion()
        : x(0.0f), y(0.0f), z(0.0f), w(1.0f)
    {
    }

    Quaternion(ValueType x, ValueType y, ValueType z, ValueType w)
        : x(x), y(y), z(z), w(w)
    {
    }

    Quaternion(const Vector3& eulerXYZ)
    {
        SetEulerXYZ(eulerXYZ);
    }

    Quaternion(std::initializer_list<float> list)
        : x(0.0f), y(0.0f), z(0.0f), w(1.0f)
    {
        auto it = list.begin();
        if (list.size() >= 4)
        {
            x = *it++;
            y = *it++;
            z = *it++;
            w = *it++;
        }
    }

    Quaternion& operator=(const Vector4& v0)
    {
        this->value = v0.value;
        return *this;
    }

    Quaternion operator*(const Quaternion& q) const
    {
        return Quaternion(
            w * q.x + x * q.w + y * q.z - z * q.y,
            w * q.y - x * q.z + y * q.w + z * q.x,
            w * q.z + x * q.y - y * q.x + z * q.w,
            w * q.w - x * q.x - y * q.y - z * q.z
        );
    }

    Vector3 operator*(const Vector3& v) const
    {
        const Vector3 qv(this->x, this->y, this->z);
        const Vector3 t = qv.Cross(v) * 2.0f;
        return v + t * this->w + qv.Cross(t);
    }

    void InitializeEulerX(ValueType angle, bool degree = true)
    {
        float radius = degree ? math::Deg2Rad(angle) : angle;
        ValueType half = radius * 0.5f;
        x = math::Sin(half);
        y = 0;
        z = 0;
        w = math::Cos(half);
    }

    void InitializeEulerY(ValueType angle, bool degree = true)
    {
        float radius = degree ? math::Deg2Rad(angle) : angle;
        ValueType half = radius * 0.5f;
        x = 0;
        y = math::Sin(half);
        z = 0;
        w = math::Cos(half);
    }

    void InitializeEulerZ(ValueType angle, bool degree = true)
    {
        float radius = degree ? math::Deg2Rad(angle) : angle;
        ValueType half = radius * 0.5f;
        x = 0;
        y = 0;
        z = math::Sin(half);
        w = math::Cos(half);
    }

    Vector4 GetVector4() const
    {
        return Vector4(x, y, z, w);
    }

    void SetEulerX(ValueType angle, bool degree = true)
    {
        Vector3 euler = GetEulerXYZ(degree);
        euler.x = angle;
        SetEulerXYZ(euler, degree);
    }

    void SetEulerY(ValueType angle, bool degree = true)
    {
        Vector3 euler = GetEulerXYZ(degree);
        euler.y = angle;
        SetEulerXYZ(euler, degree);
    }

    void SetEulerZ(ValueType angle, bool degree = true)
    {
        Vector3 euler = GetEulerXYZ(degree);
        euler.z = angle;
        SetEulerXYZ(euler, degree);
    }

    void SetEulerXYZ(const Vector3& euler, bool degree = true)
    {
        Quaternion qx, qy, qz;
        qx.InitializeEulerX(euler.x, degree);
        qy.InitializeEulerY(euler.y, degree);
        qz.InitializeEulerZ(euler.z, degree);
        *this = qz * qy * qx;
    }

    void AddEulerX(ValueType angle, bool degree = true)
    {
        SetEulerX(angle + GetEulerX(degree), degree);
    }

    void AddEulerY(ValueType angle, bool degree = true)
    {
        SetEulerY(angle + GetEulerY(degree), degree);
    }

    void AddEulerZ(ValueType angle, bool degree = true)
    {
        SetEulerZ(angle + GetEulerZ(degree), degree);
    }

    void AddEulerXYZ(Vector3 delta, bool degree = true)
    {
        SetEulerXYZ(delta + GetEulerXYZ(degree), degree);
    }

    void SetRotation(const Vector3& axis, ValueType angle, bool degree = true)
    {
        Vector3 normalizedAxis = axis.Normalize();
        ValueType radius = degree ? Deg2Rad(angle) : angle;
        ValueType half = radius * 0.5f;
        ValueType s = math::Sin(half);
        ValueType c = math::Cos(half);
        x = normalizedAxis.x * s;
        y = normalizedAxis.y * s;
        z = normalizedAxis.z * s;
        w = c;
    }

    ValueType GetEulerX(bool degree = true) const
    {
        ValueType v0 = 2.0f * (w * x + y * z);
        ValueType v1 = 1.0f - 2.0f * (x * x + y * y);
        ValueType angle = std::atan2(v0, v1);
        return degree ? Rad2Deg(angle) : angle;
    }

    ValueType GetEulerY(bool degree = true) const
    {
        ValueType v0 = 2.0f * (w * y - z * x);
        ValueType angle = 0.0f;
        if (math::TAbs(v0) >= 1.0f)
        {
            angle = std::copysign(SLUG_F32_PI / 2.0f, v0);
        }
        else
        {
            angle = std::asin(v0);
        }
        return degree ? Rad2Deg(angle) : angle;
    }

    ValueType GetEulerZ(bool degree = true) const
    {
        ValueType v0 = 2.0f * (w * z + x * y);
        ValueType v1 = 1.0f - 2.0f * (y * y + z * z);
        ValueType angle = std::atan2(v0, v1);
        return degree ? Rad2Deg(angle) : angle;
    }

    Vector3 GetEulerXYZ(bool degree = true) const
    {
        ValueType v0 = 2.0f * (w * y - z * x);
        if (math::TAbs(v0) >= 1.0f)
        {
            // Gimbal lock at Y = ±90°. Convention: Z = 0, X absorbs the remaining rotation.
            ValueType angleX = 2.0f * std::atan2(x, w);
            ValueType angleY = std::copysign(SLUG_F32_PI / 2.0f, v0);
            return degree ? Vector3(Rad2Deg(angleX), Rad2Deg(angleY), 0.0f) : Vector3(angleX, angleY, 0.0f);
        }
        return Vector3(GetEulerX(degree), GetEulerY(degree), GetEulerZ(degree));
    }

    Matrix3x3 GetMatrix3x3() const
    {
        Matrix3x3 mat;
        mat.at(0, 0) = 1 - 2 * (y * y + z * z);
        mat.at(0, 1) = 2 * (x * y - z * w);
        mat.at(0, 2) = 2 * (x * z + y * w);

        mat.at(1, 0) = 2 * (x * y + z * w);
        mat.at(1, 1) = 1 - 2 * (x * x + z * z);
        mat.at(1, 2) = 2 * (y * z - x * w);

        mat.at(2, 0) = 2 * (x * z - y * w);
        mat.at(2, 1) = 2 * (y * z + x * w);
        mat.at(2, 2) = 1 - 2 * (x * x + y * y);
        return mat;
    }

    Matrix4x4 GetMatrix4x4() const
    {
        Matrix4x4 mat;

        mat.at(0, 0) = 1 - 2 * (y * y + z * z);
        mat.at(0, 1) = 2 * (x * y - z * w);
        mat.at(0, 2) = 2 * (x * z + y * w);
        mat.at(0, 3) = 0;

        mat.at(1, 0) = 2 * (x * y + z * w);
        mat.at(1, 1) = 1 - 2 * (x * x + z * z);
        mat.at(1, 2) = 2 * (y * z - x * w);
        mat.at(1, 3) = 0;

        mat.at(2, 0) = 2 * (x * z - y * w);
        mat.at(2, 1) = 2 * (y * z + x * w);
        mat.at(2, 2) = 1 - 2 * (x * x + y * y);
        mat.at(2, 3) = 0;

        mat.at(3, 0) = 0;
        mat.at(3, 1) = 0;
        mat.at(3, 2) = 0;
        mat.at(3, 3) = 1;

        return mat;
    }

    Quaternion Inverse() const
    {
        const float lenSq = x * x + y * y + z * z + w * w;

        if (lenSq == 0.0f)
        {
            return Quaternion(0, 0, 0, 1);
        }

        const float invLen = 1.0f / lenSq;
        return Quaternion(
            -x * invLen,
            -y * invLen,
            -z * invLen,
             w * invLen
        );
    }

    static Quaternion FromMatrix(const Matrix4x4& mat)
    {
        // at(row,col) = m[col*4+row]: column-major storage
        // m[0]=R00 m[1]=R10 m[2]=R20  m[4]=R01 m[5]=R11 m[6]=R21  m[8]=R02 m[9]=R12 m[10]=R22
        const float sx = math::TSqrt(mat.m[0] * mat.m[0] + mat.m[1] * mat.m[1] + mat.m[2] * mat.m[2]);
        const float sy = math::TSqrt(mat.m[4] * mat.m[4] + mat.m[5] * mat.m[5] + mat.m[6] * mat.m[6]);
        const float sz = math::TSqrt(mat.m[8] * mat.m[8] + mat.m[9] * mat.m[9] + mat.m[10] * mat.m[10]);

        const float r00 = mat.m[0] / sx;
        const float r10 = mat.m[1] / sx;
        const float r20 = mat.m[2] / sx;
        const float r01 = mat.m[4] / sy;
        const float r11 = mat.m[5] / sy;
        const float r21 = mat.m[6] / sy;
        const float r02 = mat.m[8] / sz;
        const float r12 = mat.m[9] / sz;
        const float r22 = mat.m[10] / sz;

        const float trace = r00 + r11 + r22;
        Quaternion q;

        if (trace > 0.0f)
        {
            const float s = math::TSqrt(trace + 1.0f) * 2.0f;
            q.w = 0.25f * s;
            q.x = (r21 - r12) / s;
            q.y = (r02 - r20) / s;
            q.z = (r10 - r01) / s;
        }
        else if (r00 > r11 && r00 > r22)
        {
            const float s = math::TSqrt(1.0f + r00 - r11 - r22) * 2.0f;
            q.w = (r21 - r12) / s;
            q.x = 0.25f * s;
            q.y = (r01 + r10) / s;
            q.z = (r02 + r20) / s;
        }
        else if (r11 > r22)
        {
            const float s = math::TSqrt(1.0f + r11 - r00 - r22) * 2.0f;
            q.w = (r02 - r20) / s;
            q.x = (r01 + r10) / s;
            q.y = 0.25f * s;
            q.z = (r12 + r21) / s;
        }
        else
        {
            const float s = math::TSqrt(1.0f + r22 - r00 - r11) * 2.0f;
            q.w = (r10 - r01) / s;
            q.x = (r02 + r20) / s;
            q.y = (r12 + r21) / s;
            q.z = 0.25f * s;
        }

        return q;
    }
};
}
