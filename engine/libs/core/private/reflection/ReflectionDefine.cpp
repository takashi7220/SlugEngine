#include "core/reflection/ReflectionDefine.hpp"
#include "core/reflection/ReflectionService.hpp"

#define SLUG_BUILTIN_REFLECTION_TYPES(Apply) \
    Apply(int8_t)                            \
    Apply(uint8_t)                           \
    Apply(int16_t)                           \
    Apply(uint16_t)                          \
    Apply(int32_t)                           \
    Apply(uint32_t)                          \
    Apply(int64_t)                           \
    Apply(uint64_t)                          \
    Apply(float)                             \
    Apply(double)

namespace slug::core
{

#define SLUG_DEFINE_BUILTIN_REFLECTION_TYPE_RESOLVER(T) SLUG_DEFINE_REFLECTION_TYPE_RESOLVER(T, #T)
SLUG_BUILTIN_REFLECTION_TYPES(SLUG_DEFINE_BUILTIN_REFLECTION_TYPE_RESOLVER)
#undef SLUG_DEFINE_BUILTIN_REFLECTION_TYPE_RESOLVER

void ReflectionService::RegisterBuiltinTypes()
{
#define SLUG_REGISTER_BUILTIN_REFLECTION_TYPE(T) m_registry.RegisterType<T>(#T);
    SLUG_BUILTIN_REFLECTION_TYPES(SLUG_REGISTER_BUILTIN_REFLECTION_TYPE)
#undef SLUG_REGISTER_BUILTIN_REFLECTION_TYPE
}

}

#undef SLUG_BUILTIN_REFLECTION_TYPES
