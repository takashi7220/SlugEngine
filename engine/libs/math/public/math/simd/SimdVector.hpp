#pragma once

namespace slug::math
{

struct alignas(16) SimdVector
{
    float m_data[4];

    SimdVector() noexcept = default;
};

}

#if defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__) || defined(__i386__)
#define SLUG_SIMD_SSE
#include <intrin.h>
#else
#include <cmath>
#endif

namespace slug::math::simd_vector
{

#if defined(SLUG_SIMD_SSE)

namespace detail
{

inline __m128 Load(const SimdVector& v) noexcept
{
    return _mm_load_ps(v.m_data);
}

inline SimdVector Store(__m128 xmm) noexcept
{
    SimdVector v;
    _mm_store_ps(v.m_data, xmm);
    return v;
}

} // namespace detail

inline SimdVector Zero() noexcept
{
    return detail::Store(_mm_setzero_ps());
}

inline void Load(SimdVector& v, const float* ptr, size_t count = 4)
{
    if (ptr == nullptr || count > 4)
    {
        return;
    }

    switch (count)
    {
    case 4:
        v = detail::Store(_mm_loadu_ps(ptr));
        break;

    case 3:
        v = detail::Store(_mm_set_ps(0.0f, ptr[2], ptr[1], ptr[0]));
        break;

    case 2:
        v = detail::Store(_mm_set_ps(0.0f, 0.0f, ptr[1], ptr[0]));
        break;

    case 1:
        v = detail::Store(_mm_set_ps(0.0f, 0.0f, 0.0f, ptr[0]));
        break;

    default:
        v = detail::Store(_mm_setzero_ps());
        break;
    }
}

inline void Store(const SimdVector& v, float* ptr, size_t count = 4)
{
    if (ptr == nullptr || count > 4)
    {
        return;
    }

    alignas(16) float temp[4];
    _mm_store_ps(temp, detail::Load(v));

    for (size_t i = 0; i < count; ++i)
    {
        ptr[i] = temp[i];
    }
}

inline bool Equal(const SimdVector& v0, const SimdVector& v1) noexcept
{
    const __m128 diff = _mm_sub_ps(detail::Load(v0), detail::Load(v1));
    const __m128 signMask = _mm_set1_ps(-0.0f);
    const __m128 absDiff = _mm_andnot_ps(signMask, diff);
    const __m128 eps = _mm_set1_ps(1e-6f);
    const __m128 cmp = _mm_cmple_ps(absDiff, eps);
    return _mm_movemask_ps(cmp) == 0b1111;
}

inline void SetX(SimdVector& v, float x)
{
    alignas(16) float tmp[4];
    Store(v, tmp);
    tmp[0] = x;
    Load(v, tmp);
}

inline void SetY(SimdVector& v, float y)
{
    alignas(16) float tmp[4];
    Store(v, tmp);
    tmp[1] = y;
    Load(v, tmp);
}

inline void SetZ(SimdVector& v, float z)
{
    alignas(16) float tmp[4];
    Store(v, tmp);
    tmp[2] = z;
    Load(v, tmp);
}

inline void SetW(SimdVector& v, float w)
{
    alignas(16) float tmp[4];
    Store(v, tmp);
    tmp[3] = w;
    Load(v, tmp);
}

inline float GetX(const SimdVector& v) noexcept
{
    return _mm_cvtss_f32(detail::Load(v));
}

inline float GetY(const SimdVector& v) noexcept
{
    __m128 xmm = detail::Load(v);
    return _mm_cvtss_f32(_mm_shuffle_ps(xmm, xmm, _MM_SHUFFLE(1, 1, 1, 1)));
}

inline float GetZ(const SimdVector& v) noexcept
{
    __m128 xmm = detail::Load(v);
    return _mm_cvtss_f32(_mm_shuffle_ps(xmm, xmm, _MM_SHUFFLE(2, 2, 2, 2)));
}

inline float GetW(const SimdVector& v) noexcept
{
    __m128 xmm = detail::Load(v);
    return _mm_cvtss_f32(_mm_shuffle_ps(xmm, xmm, _MM_SHUFFLE(3, 3, 3, 3)));
}

inline SimdVector Add(const SimdVector& v0, float v1) noexcept
{
    return detail::Store(_mm_add_ps(detail::Load(v0), _mm_set1_ps(v1)));
}

inline SimdVector Sub(const SimdVector& v0, float v1) noexcept
{
    return detail::Store(_mm_sub_ps(detail::Load(v0), _mm_set1_ps(v1)));
}

inline SimdVector Mul(const SimdVector& v0, float v1) noexcept
{
    return detail::Store(_mm_mul_ps(detail::Load(v0), _mm_set1_ps(v1)));
}

inline SimdVector Div(const SimdVector& v0, float v1) noexcept
{
    return detail::Store(_mm_div_ps(detail::Load(v0), _mm_set1_ps(v1)));
}

inline SimdVector Add(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return detail::Store(_mm_add_ps(detail::Load(v0), detail::Load(v1)));
}

inline SimdVector Sub(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return detail::Store(_mm_sub_ps(detail::Load(v0), detail::Load(v1)));
}

inline SimdVector Mul(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return detail::Store(_mm_mul_ps(detail::Load(v0), detail::Load(v1)));
}

inline SimdVector Div(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return detail::Store(_mm_div_ps(detail::Load(v0), detail::Load(v1)));
}

inline SimdVector Cross(const SimdVector& v0, const SimdVector& v1) noexcept
{
    __m128 xmm0 = detail::Load(v0);
    __m128 xmm1 = detail::Load(v1);

    const __m128 a_yzx = _mm_shuffle_ps(xmm0, xmm0, _MM_SHUFFLE(3, 0, 2, 1));
    const __m128 b_zxy = _mm_shuffle_ps(xmm1, xmm1, _MM_SHUFFLE(3, 1, 0, 2));

    const __m128 a_zxy = _mm_shuffle_ps(xmm0, xmm0, _MM_SHUFFLE(3, 1, 0, 2));
    const __m128 b_yzx = _mm_shuffle_ps(xmm1, xmm1, _MM_SHUFFLE(3, 0, 2, 1));

    __m128 result = _mm_sub_ps(_mm_mul_ps(a_yzx, b_zxy), _mm_mul_ps(a_zxy, b_yzx));
    result = _mm_blend_ps(result, _mm_setzero_ps(), 0b1000);

    return detail::Store(result);
}

inline SimdVector Normalize(const SimdVector& v) noexcept
{
    __m128 xmm = detail::Load(v);
    const __m128 dot = _mm_dp_ps(xmm, xmm, 0b11111111);
    const __m128 length = _mm_sqrt_ps(dot);
    const __m128 epsilon = _mm_set1_ps(1.0e-8f);
    const __m128 safeLength = _mm_max_ps(length, epsilon);
    return detail::Store(_mm_div_ps(xmm, safeLength));
}

inline SimdVector NormalizeXYZ(const SimdVector& v) noexcept
{
    __m128 xmm = detail::Load(v);
    const __m128 dot = _mm_dp_ps(xmm, xmm, 0b01111111);
    const __m128 length = _mm_sqrt_ps(dot);
    const __m128 epsilon = _mm_set1_ps(1.0e-8f);
    const __m128 safeLength = _mm_max_ps(length, epsilon);
    const __m128 normalized = _mm_div_ps(xmm, safeLength);
    const __m128 result = _mm_blend_ps(normalized, xmm, 0b1000);
    return detail::Store(result);
}

inline float Dot(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return _mm_cvtss_f32(_mm_dp_ps(detail::Load(v0), detail::Load(v1), 0b11110001));
}

inline float DotXYZ(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return _mm_cvtss_f32(_mm_dp_ps(detail::Load(v0), detail::Load(v1), 0b01110001));
}

inline float Length(const SimdVector& v) noexcept
{
    __m128 xmm = detail::Load(v);
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_dp_ps(xmm, xmm, 0b11110001)));
}

inline float LengthXYZ(const SimdVector& v) noexcept
{
    __m128 xmm = detail::Load(v);
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_dp_ps(xmm, xmm, 0b01110001)));
}

#else // scalar fallback

inline SimdVector Zero() noexcept
{
    SimdVector v;
    v.m_data[0] = 0.0f;
    v.m_data[1] = 0.0f;
    v.m_data[2] = 0.0f;
    v.m_data[3] = 0.0f;
    return v;
}

inline void Load(SimdVector& v, const float* ptr, size_t count = 4)
{
    if (ptr == nullptr || count > 4)
    {
        return;
    }
    for (size_t i = 0; i < 4; ++i)
    {
        v.m_data[i] = (i < count) ? ptr[i] : 0.0f;
    }
}

inline void Store(const SimdVector& v, float* ptr, size_t count = 4)
{
    if (ptr == nullptr || count > 4)
    {
        return;
    }
    for (size_t i = 0; i < count; ++i)
    {
        ptr[i] = v.m_data[i];
    }
}

inline bool Equal(const SimdVector& v0, const SimdVector& v1) noexcept
{
    for (int i = 0; i < 4; ++i)
    {
        float diff = v0.m_data[i] - v1.m_data[i];
        if (diff < 0.0f) diff = -diff;
        if (diff > 1e-6f) return false;
    }
    return true;
}

inline void SetX(SimdVector& v, float x) noexcept
{
    v.m_data[0] = x;
}
inline void SetY(SimdVector& v, float y) noexcept
{
    v.m_data[1] = y;
}
inline void SetZ(SimdVector& v, float z) noexcept
{
    v.m_data[2] = z;
}
inline void SetW(SimdVector& v, float w) noexcept
{
    v.m_data[3] = w;
}

inline float GetX(const SimdVector& v) noexcept
{
    return v.m_data[0];
}
inline float GetY(const SimdVector& v) noexcept
{
    return v.m_data[1];
}
inline float GetZ(const SimdVector& v) noexcept
{
    return v.m_data[2];
}
inline float GetW(const SimdVector& v) noexcept
{
    return v.m_data[3];
}

inline SimdVector Add(const SimdVector& v0, float v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] + v1;
    return r;
}

inline SimdVector Sub(const SimdVector& v0, float v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] - v1;
    return r;
}

inline SimdVector Mul(const SimdVector& v0, float v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] * v1;
    return r;
}

inline SimdVector Div(const SimdVector& v0, float v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] / v1;
    return r;
}

inline SimdVector Add(const SimdVector& v0, const SimdVector& v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] + v1.m_data[i];
    return r;
}

inline SimdVector Sub(const SimdVector& v0, const SimdVector& v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] - v1.m_data[i];
    return r;
}

inline SimdVector Mul(const SimdVector& v0, const SimdVector& v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] * v1.m_data[i];
    return r;
}

inline SimdVector Div(const SimdVector& v0, const SimdVector& v1) noexcept
{
    SimdVector r;
    for (int i = 0; i < 4; ++i) r.m_data[i] = v0.m_data[i] / v1.m_data[i];
    return r;
}

inline SimdVector Cross(const SimdVector& v0, const SimdVector& v1) noexcept
{
    SimdVector r;
    r.m_data[0] = v0.m_data[1] * v1.m_data[2] - v0.m_data[2] * v1.m_data[1];
    r.m_data[1] = v0.m_data[2] * v1.m_data[0] - v0.m_data[0] * v1.m_data[2];
    r.m_data[2] = v0.m_data[0] * v1.m_data[1] - v0.m_data[1] * v1.m_data[0];
    r.m_data[3] = 0.0f;
    return r;
}

inline SimdVector Normalize(const SimdVector& v) noexcept
{
    float dot =
        v.m_data[0] * v.m_data[0] + v.m_data[1] * v.m_data[1] + v.m_data[2] * v.m_data[2] + v.m_data[3] * v.m_data[3];
    float len = std::sqrt(dot);
    float safeLen = len < 1.0e-8f ? 1.0e-8f : len;
    return Div(v, safeLen);
}

inline SimdVector NormalizeXYZ(const SimdVector& v) noexcept
{
    float dot = v.m_data[0] * v.m_data[0] + v.m_data[1] * v.m_data[1] + v.m_data[2] * v.m_data[2];
    float len = std::sqrt(dot);
    float safeLen = len < 1.0e-8f ? 1.0e-8f : len;
    SimdVector r;
    r.m_data[0] = v.m_data[0] / safeLen;
    r.m_data[1] = v.m_data[1] / safeLen;
    r.m_data[2] = v.m_data[2] / safeLen;
    r.m_data[3] = v.m_data[3];
    return r;
}

inline float Dot(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return v0.m_data[0] * v1.m_data[0] + v0.m_data[1] * v1.m_data[1] + v0.m_data[2] * v1.m_data[2] +
        v0.m_data[3] * v1.m_data[3];
}

inline float DotXYZ(const SimdVector& v0, const SimdVector& v1) noexcept
{
    return v0.m_data[0] * v1.m_data[0] + v0.m_data[1] * v1.m_data[1] + v0.m_data[2] * v1.m_data[2];
}

inline float Length(const SimdVector& v) noexcept
{
    return std::sqrt(Dot(v, v));
}

inline float LengthXYZ(const SimdVector& v) noexcept
{
    return std::sqrt(DotXYZ(v, v));
}

#endif // SLUG_SIMD_SSE

} // namespace slug::math::simd_vector
