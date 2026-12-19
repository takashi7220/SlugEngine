#pragma once
#include "core/reflection/Reflection.hpp"

namespace slug::test::reflection
{

SLUG_CODE_GENERATE(SLUG_GENERATE_REFLECTION(Vec2))
struct Vec2
{
    SLUG_DECLARE_REFLECTION();

    Vec2() = default;
    Vec2(float _x, float _y) : x(_x), y(_y)
    {
    }

    float x = 0.0f;
    float y = 0.0f;
};

SLUG_CODE_GENERATE(SLUG_GENERATE_REFLECTION(Counter))
class Counter
{
public:
    SLUG_DECLARE_REFLECTION();

    Counter() = default;

    int m_direct = 0;

    int GetValue() const
    {
        return m_value;
    }
    void SetValue(int v)
    {
        m_value = v;
    }
    void Increment()
    {
        ++m_value;
    }
    int IncrementAndGet()
    {
        return ++m_value;
    }

private:
    int m_value = 0;
};

SLUG_CODE_GENERATE(SLUG_GENERATE_REFLECTION(Animal))
class Animal
{
public:
    SLUG_DECLARE_REFLECTION();
    int m_legCount = 4;
};

SLUG_CODE_GENERATE(SLUG_GENERATE_REFLECTION(Dog))
class Dog : public Animal
{
public:
    SLUG_DECLARE_REFLECTION();
    int m_tailCount = 1;
};

SLUG_DECLARE_REFLECTION_TYPE_RESOLVER(Vec2);
SLUG_DECLARE_REFLECTION_TYPE_RESOLVER(Counter);
SLUG_DECLARE_REFLECTION_TYPE_RESOLVER(Animal);
SLUG_DECLARE_REFLECTION_TYPE_RESOLVER(Vec2);

}
