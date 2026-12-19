#include "core/reflection/Reflection.hpp"
#include "Reflection.hpp"

using namespace slug::test::reflection;

SLUG_REGISTER_REFLECTION(int32_t, int32_t)
{
    registry.RegisterType<int32_t>("int32_t");
}

SLUG_REGISTER_REFLECTION(float, float)
{
    registry.RegisterType<float>("float");
}

SLUG_REGISTER_REFLECTION(slug::test::reflection::Vec2, Vec2)
{
    slug::core::Type& t = registry.RegisterType<Vec2>("Vec2");
    slug::core::TypeRegister<Vec2>(t)
        .constructor<float, float>()
        .property("x", &Vec2::x)
        .property("y", &Vec2::y);
}

SLUG_REGISTER_REFLECTION(slug::test::reflection::Counter, Counter)
{
    slug::core::Type& t = registry.RegisterType<Counter>("Counter");
    slug::core::TypeRegister<Counter>(t)
        .constructor<>()
        .property("direct", &Counter::m_direct)
        .property("value", &Counter::GetValue, &Counter::SetValue)
        .property_readonly("valueRo", &Counter::GetValue)
        .method("Increment", &Counter::Increment)
        .method("IncrementAndGet", &Counter::IncrementAndGet)
        .method("GetValue", &Counter::GetValue);
}

SLUG_REGISTER_REFLECTION(slug::test::reflection::Animal, Animal)
{
    slug::core::Type& t = registry.RegisterType<Animal>("Animal");
    slug::core::TypeRegister<Animal>(t)
        .constructor<>()
        .property("legCount", &Animal::m_legCount);
}

SLUG_REGISTER_REFLECTION(slug::test::reflection::Dog, Dog)
{
    slug::core::Type& t = registry.RegisterType<Dog>("Dog");
    slug::core::TypeRegister<Dog>(t)
        .base<Animal>()
        .constructor<>()
        .property("tailCount", &Dog::m_tailCount);
}
