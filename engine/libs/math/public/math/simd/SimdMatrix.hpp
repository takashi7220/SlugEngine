#pragma once

#include "math/simd/SimdVector.hpp"
#include "math/Math.hpp"
#include <cmath>

namespace slug::math
{

struct SimdMatrix
{
    SimdVector col[4];
};

namespace simd_matrix
{

#if defined(SLUG_SIMD_SSE)

template<int32_t Lane>
inline float GetLane(__m128 v) noexcept
{
    static_assert(0 <= Lane && Lane < 4);

    if constexpr (Lane == 0)
    {
        return _mm_cvtss_f32(v);
    }
    else
    {
        return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(Lane, Lane, Lane, Lane)));
    }
}

template<int32_t Pivot, int32_t Row>
inline void EliminateRow(__m128 a[4], __m128 inv[4]) noexcept
{
    if constexpr (Pivot != Row)
    {
        const __m128 factor = _mm_set1_ps(GetLane<Pivot>(a[Row]));
        a[Row] = _mm_sub_ps(a[Row], _mm_mul_ps(factor, a[Pivot]));
        inv[Row] = _mm_sub_ps(inv[Row], _mm_mul_ps(factor, inv[Pivot]));
    }
}

template<int32_t Pivot>
inline bool PivotStep(__m128 a[4], __m128 inv[4]) noexcept
{
    int32_t maxRow = Pivot;
    float maxVal = math::TAbs(GetLane<Pivot>(a[Pivot]));
    for (int32_t r = Pivot + 1; r < 4; ++r)
    {
        const float val = math::TAbs(GetLane<Pivot>(a[r]));
        if (val > maxVal)
        {
            maxVal = val;
            maxRow = r;
        }
    }

    if (maxVal < 1.0e-8f)
    {
        return false;
    }

    if (maxRow != Pivot)
    {
        const __m128 tmpA = a[Pivot];
        a[Pivot] = a[maxRow];
        a[maxRow] = tmpA;
        const __m128 tmpInv = inv[Pivot];
        inv[Pivot] = inv[maxRow];
        inv[maxRow] = tmpInv;
    }

    const __m128 invDiag = _mm_set1_ps(1.0f / GetLane<Pivot>(a[Pivot]));
    a[Pivot] = _mm_mul_ps(a[Pivot], invDiag);
    inv[Pivot] = _mm_mul_ps(inv[Pivot], invDiag);

    EliminateRow<Pivot, 0>(a, inv);
    EliminateRow<Pivot, 1>(a, inv);
    EliminateRow<Pivot, 2>(a, inv);
    EliminateRow<Pivot, 3>(a, inv);

    return true;
}

inline SimdMatrix Zero() noexcept
{
    SimdMatrix m;
    const __m128 zero = _mm_setzero_ps();
    m.col[0] = simd_vector::detail::Store(zero);
    m.col[1] = simd_vector::detail::Store(zero);
    m.col[2] = simd_vector::detail::Store(zero);
    m.col[3] = simd_vector::detail::Store(zero);
    return m;
}

inline SimdMatrix Identity() noexcept
{
    SimdMatrix m;
    m.col[0] = simd_vector::detail::Store(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f));
    m.col[1] = simd_vector::detail::Store(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));
    m.col[2] = simd_vector::detail::Store(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));
    m.col[3] = simd_vector::detail::Store(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));
    return m;
}

inline void Load(SimdMatrix& m, const float* ptr)
{
    if (ptr == nullptr)
        return;
    m.col[0] = simd_vector::detail::Store(_mm_loadu_ps(ptr + 0));
    m.col[1] = simd_vector::detail::Store(_mm_loadu_ps(ptr + 4));
    m.col[2] = simd_vector::detail::Store(_mm_loadu_ps(ptr + 8));
    m.col[3] = simd_vector::detail::Store(_mm_loadu_ps(ptr + 12));
}

inline void Store(const SimdMatrix& m, float* ptr)
{
    if (ptr == nullptr)
        return;
    _mm_storeu_ps(ptr + 0, simd_vector::detail::Load(m.col[0]));
    _mm_storeu_ps(ptr + 4, simd_vector::detail::Load(m.col[1]));
    _mm_storeu_ps(ptr + 8, simd_vector::detail::Load(m.col[2]));
    _mm_storeu_ps(ptr + 12, simd_vector::detail::Load(m.col[3]));
}

inline bool Equal(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    const __m128 eps = _mm_set1_ps(1e-6f);
    const __m128 signMask = _mm_set1_ps(-0.0f);
    for (int i = 0; i < 4; ++i)
    {
        const __m128 absDiff = _mm_andnot_ps(
            signMask, _mm_sub_ps(simd_vector::detail::Load(m0.col[i]), simd_vector::detail::Load(m1.col[i])));
        if (_mm_movemask_ps(_mm_cmple_ps(absDiff, eps)) != 0b1111)
            return false;
    }
    return true;
}

inline SimdMatrix Add(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
    {
        r.col[i] = simd_vector::detail::Store(
            _mm_add_ps(simd_vector::detail::Load(m0.col[i]), simd_vector::detail::Load(m1.col[i])));
    }
    return r;
}

inline SimdMatrix Sub(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
    {
        r.col[i] = simd_vector::detail::Store(
            _mm_sub_ps(simd_vector::detail::Load(m0.col[i]), simd_vector::detail::Load(m1.col[i])));
    }
    return r;
}

inline SimdVector MulVector(const SimdMatrix& m, const SimdVector& v) noexcept
{
    __m128 xmmV = simd_vector::detail::Load(v);
    const __m128 vx = _mm_shuffle_ps(xmmV, xmmV, _MM_SHUFFLE(0, 0, 0, 0));
    const __m128 vy = _mm_shuffle_ps(xmmV, xmmV, _MM_SHUFFLE(1, 1, 1, 1));
    const __m128 vz = _mm_shuffle_ps(xmmV, xmmV, _MM_SHUFFLE(2, 2, 2, 2));
    const __m128 vw = _mm_shuffle_ps(xmmV, xmmV, _MM_SHUFFLE(3, 3, 3, 3));
    return simd_vector::detail::Store(_mm_add_ps(_mm_add_ps(_mm_mul_ps(simd_vector::detail::Load(m.col[0]), vx),
                                                     _mm_mul_ps(simd_vector::detail::Load(m.col[1]), vy)),
        _mm_add_ps(
            _mm_mul_ps(simd_vector::detail::Load(m.col[2]), vz), _mm_mul_ps(simd_vector::detail::Load(m.col[3]), vw))));
}

inline SimdMatrix Mul(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    SimdMatrix r;
    r.col[0] = MulVector(m0, m1.col[0]);
    r.col[1] = MulVector(m0, m1.col[1]);
    r.col[2] = MulVector(m0, m1.col[2]);
    r.col[3] = MulVector(m0, m1.col[3]);
    return r;
}

inline SimdMatrix Add(const SimdMatrix& m, float s) noexcept
{
    const __m128 scalar = _mm_set1_ps(s);
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
    {
        r.col[i] = simd_vector::detail::Store(_mm_add_ps(simd_vector::detail::Load(m.col[i]), scalar));
    }
    return r;
}

inline SimdMatrix Sub(const SimdMatrix& m, float s) noexcept
{
    const __m128 scalar = _mm_set1_ps(s);
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
    {
        r.col[i] = simd_vector::detail::Store(_mm_sub_ps(simd_vector::detail::Load(m.col[i]), scalar));
    }
    return r;
}

inline SimdMatrix Mul(const SimdMatrix& m, float s) noexcept
{
    const __m128 scalar = _mm_set1_ps(s);
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
    {
        r.col[i] = simd_vector::detail::Store(_mm_mul_ps(simd_vector::detail::Load(m.col[i]), scalar));
    }
    return r;
}

inline SimdMatrix Div(const SimdMatrix& m, float s) noexcept
{
    const __m128 scalar = _mm_set1_ps(s);
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
    {
        r.col[i] = simd_vector::detail::Store(_mm_div_ps(simd_vector::detail::Load(m.col[i]), scalar));
    }
    return r;
}

inline SimdMatrix Transpose(const SimdMatrix& m) noexcept
{
    __m128 c0 = simd_vector::detail::Load(m.col[0]);
    __m128 c1 = simd_vector::detail::Load(m.col[1]);
    __m128 c2 = simd_vector::detail::Load(m.col[2]);
    __m128 c3 = simd_vector::detail::Load(m.col[3]);

    const __m128 a = _mm_unpacklo_ps(c0, c1);
    const __m128 b = _mm_unpacklo_ps(c2, c3);
    const __m128 c = _mm_unpackhi_ps(c0, c1);
    const __m128 d = _mm_unpackhi_ps(c2, c3);

    SimdMatrix r;
    r.col[0] = simd_vector::detail::Store(_mm_movelh_ps(a, b));
    r.col[1] = simd_vector::detail::Store(_mm_movehl_ps(b, a));
    r.col[2] = simd_vector::detail::Store(_mm_movelh_ps(c, d));
    r.col[3] = simd_vector::detail::Store(_mm_movehl_ps(d, c));
    return r;
}

inline SimdMatrix Inverse(const SimdMatrix& m)
{
    __m128 a[4] = {
        simd_vector::detail::Load(m.col[0]),
        simd_vector::detail::Load(m.col[1]),
        simd_vector::detail::Load(m.col[2]),
        simd_vector::detail::Load(m.col[3]),
    };

    _MM_TRANSPOSE4_PS(a[0], a[1], a[2], a[3]);

    __m128 inv[4] = {
        _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f),
        _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f),
        _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f),
        _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f),
    };

    if (!PivotStep<0>(a, inv)) return Zero();
    if (!PivotStep<1>(a, inv)) return Zero();
    if (!PivotStep<2>(a, inv)) return Zero();
    if (!PivotStep<3>(a, inv)) return Zero();

    _MM_TRANSPOSE4_PS(inv[0], inv[1], inv[2], inv[3]);

    SimdMatrix result;
    result.col[0] = simd_vector::detail::Store(inv[0]);
    result.col[1] = simd_vector::detail::Store(inv[1]);
    result.col[2] = simd_vector::detail::Store(inv[2]);
    result.col[3] = simd_vector::detail::Store(inv[3]);
    return result;
}

inline float Determinant(const SimdMatrix& m)
{
    alignas(16) float e[16];
    Store(m, e);

    const float s0 = e[10] * e[15] - e[14] * e[11];
    const float s1 = e[6] * e[15] - e[14] * e[7];
    const float s2 = e[6] * e[11] - e[10] * e[7];
    const float s3 = e[2] * e[15] - e[14] * e[3];
    const float s4 = e[2] * e[11] - e[10] * e[3];
    const float s5 = e[2] * e[7] - e[6] * e[3];

    return e[0] * (e[5] * s0 - e[9] * s1 + e[13] * s2) - e[4] * (e[1] * s0 - e[9] * s3 + e[13] * s4) +
        e[8] * (e[1] * s1 - e[5] * s3 + e[13] * s5) - e[12] * (e[1] * s2 - e[5] * s4 + e[9] * s5);
}

#else // scalar fallback

inline SimdMatrix Zero() noexcept
{
    SimdMatrix m;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) m.col[i].m_data[j] = 0.0f;
    return m;
}

inline SimdMatrix Identity() noexcept
{
    SimdMatrix m = Zero();
    m.col[0].m_data[0] = 1.0f;
    m.col[1].m_data[1] = 1.0f;
    m.col[2].m_data[2] = 1.0f;
    m.col[3].m_data[3] = 1.0f;
    return m;
}

inline void Load(SimdMatrix& m, const float* ptr)
{
    if (ptr == nullptr) return;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) m.col[i].m_data[j] = ptr[i * 4 + j];
}

inline void Store(const SimdMatrix& m, float* ptr)
{
    if (ptr == nullptr) return;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) ptr[i * 4 + j] = m.col[i].m_data[j];
}

inline bool Equal(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
        {
            float diff = m0.col[i].m_data[j] - m1.col[i].m_data[j];
            if (diff < 0.0f) diff = -diff;
            if (diff > 1e-6f) return false;
        }
    return true;
}

inline SimdMatrix Add(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) r.col[i].m_data[j] = m0.col[i].m_data[j] + m1.col[i].m_data[j];
    return r;
}

inline SimdMatrix Sub(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) r.col[i].m_data[j] = m0.col[i].m_data[j] - m1.col[i].m_data[j];
    return r;
}

inline SimdVector MulVector(const SimdMatrix& m, const SimdVector& v) noexcept
{
    SimdVector r;
    for (int row = 0; row < 4; ++row)
    {
        float sum = 0.0f;
        for (int col = 0; col < 4; ++col) sum += m.col[col].m_data[row] * v.m_data[col];
        r.m_data[row] = sum;
    }
    return r;
}

inline SimdMatrix Mul(const SimdMatrix& m0, const SimdMatrix& m1) noexcept
{
    SimdMatrix r;
    r.col[0] = MulVector(m0, m1.col[0]);
    r.col[1] = MulVector(m0, m1.col[1]);
    r.col[2] = MulVector(m0, m1.col[2]);
    r.col[3] = MulVector(m0, m1.col[3]);
    return r;
}

inline SimdMatrix Add(const SimdMatrix& m, float s) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) r.col[i].m_data[j] = m.col[i].m_data[j] + s;
    return r;
}

inline SimdMatrix Sub(const SimdMatrix& m, float s) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) r.col[i].m_data[j] = m.col[i].m_data[j] - s;
    return r;
}

inline SimdMatrix Mul(const SimdMatrix& m, float s) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) r.col[i].m_data[j] = m.col[i].m_data[j] * s;
    return r;
}

inline SimdMatrix Div(const SimdMatrix& m, float s) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) r.col[i].m_data[j] = m.col[i].m_data[j] / s;
    return r;
}

inline SimdMatrix Transpose(const SimdMatrix& m) noexcept
{
    SimdMatrix r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) r.col[j].m_data[i] = m.col[i].m_data[j];
    return r;
}

template<int32_t Pivot, int32_t Row>
inline void EliminateRow(SimdVector a[4], SimdVector inv[4]) noexcept
{
    if constexpr (Pivot != Row)
    {
        const float factor = a[Row].m_data[Pivot];
        for (int c = 0; c < 4; ++c)
        {
            a[Row].m_data[c] -= factor * a[Pivot].m_data[c];
            inv[Row].m_data[c] -= factor * inv[Pivot].m_data[c];
        }
    }
}

template<int32_t Pivot>
inline bool PivotStep(SimdVector a[4], SimdVector inv[4]) noexcept
{
    int32_t maxRow = Pivot;
    float maxVal = math::TAbs(a[Pivot].m_data[Pivot]);
    for (int32_t r = Pivot + 1; r < 4; ++r)
    {
        const float val = math::TAbs(a[r].m_data[Pivot]);
        if (val > maxVal)
        {
            maxVal = val;
            maxRow = r;
        }
    }

    if (maxVal < 1.0e-8f)
        return false;

    if (maxRow != Pivot)
    {
        const SimdVector tmpA = a[Pivot];
        a[Pivot] = a[maxRow];
        a[maxRow] = tmpA;
        const SimdVector tmpInv = inv[Pivot];
        inv[Pivot] = inv[maxRow];
        inv[maxRow] = tmpInv;
    }

    const float invDiag = 1.0f / a[Pivot].m_data[Pivot];
    for (int c = 0; c < 4; ++c)
    {
        a[Pivot].m_data[c] *= invDiag;
        inv[Pivot].m_data[c] *= invDiag;
    }

    EliminateRow<Pivot, 0>(a, inv);
    EliminateRow<Pivot, 1>(a, inv);
    EliminateRow<Pivot, 2>(a, inv);
    EliminateRow<Pivot, 3>(a, inv);

    return true;
}

inline SimdMatrix Inverse(const SimdMatrix& m)
{
    // Transpose to row-major for Gauss-Jordan
    SimdMatrix mt = Transpose(m);
    SimdVector a[4] = { mt.col[0], mt.col[1], mt.col[2], mt.col[3] };

    SimdVector inv[4] = { simd_vector::Zero(), simd_vector::Zero(), simd_vector::Zero(), simd_vector::Zero() };
    inv[0].m_data[0] = 1.0f;
    inv[1].m_data[1] = 1.0f;
    inv[2].m_data[2] = 1.0f;
    inv[3].m_data[3] = 1.0f;

    if (!PivotStep<0>(a, inv)) return Zero();
    if (!PivotStep<1>(a, inv)) return Zero();
    if (!PivotStep<2>(a, inv)) return Zero();
    if (!PivotStep<3>(a, inv)) return Zero();

    // Convert rows back to columns
    SimdMatrix tmp;
    tmp.col[0] = inv[0];
    tmp.col[1] = inv[1];
    tmp.col[2] = inv[2];
    tmp.col[3] = inv[3];
    return Transpose(tmp);
}

inline float Determinant(const SimdMatrix& m)
{
    alignas(16) float e[16];
    Store(m, e);

    const float s0 = e[10] * e[15] - e[14] * e[11];
    const float s1 = e[6] * e[15] - e[14] * e[7];
    const float s2 = e[6] * e[11] - e[10] * e[7];
    const float s3 = e[2] * e[15] - e[14] * e[3];
    const float s4 = e[2] * e[11] - e[10] * e[3];
    const float s5 = e[2] * e[7] - e[6] * e[3];

    return
        e[0] * (e[5] * s0 - e[9] * s1 + e[13] * s2) -
        e[4] * (e[1] * s0 - e[9] * s3 + e[13] * s4) +
        e[8] * (e[1] * s1 - e[5] * s3 + e[13] * s5) -
        e[12] * (e[1] * s2 - e[5] * s4 + e[9] * s5);
}

#endif // SLUG_SIMD_SSE

} // namespace simd_matrix
} // namespace slug::math
