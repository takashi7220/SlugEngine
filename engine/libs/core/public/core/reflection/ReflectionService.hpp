#pragma once

#include "core/reflection/Registration.hpp"
#include "core/reflection/ReflectionUtility.hpp"
#include "core/service/ServiceProvider.hpp"

namespace slug::core
{

class ReflectionService : public IService
{
public:
    SLUG_SERVICE_REGISTER(ReflectionService)
    ReflectionService();
    ReflectionRegistry& GetRegistry();
    static ReflectionRegistry* GetStaticRegistry();
private:
    void RegisterBuiltinTypes();

    ReflectionRegistry m_registry;
    static ReflectionRegistry* m_staticRegistryPtr;
};
using ReflectionServicePtr = core::TReferencePtr<ReflectionService>;
}

#define SLUG_DEFINE_REFLECTION_TYPE_RESOLVER(T, NameLiteral)                                                       \
    const slug::core::Type& ResolveType(slug::core::TypeTag<T>)                                                    \
    {                                                                                                              \
        const slug::core::Type* type = slug::core::ReflectionService::GetStaticRegistry()->FindType(NameLiteral);  \
        if (!type)                                                                                                 \
        {                                                                                                          \
            SLUG_THROW_EXCEPTION("Type not registered: " NameLiteral);                                             \
        }                                                                                                          \
        return *type;                                                                                              \
    }

#define SLUG_REGISTER_REFLECTION(T, Name)                                                                      \
    SLUG_DEFINE_REFLECTION_TYPE_RESOLVER(T, #Name)                                                              \
    static void RegisterReflectionInfo_##Name(slug::core::ReflectionRegistry& registry);                        \
    static slug::core::ReflectionUtility::Factory g_reflectionRegistry_##Name                                   \
    {                                                                                                           \
        [](slug::core::ReflectionRegistry& registry) -> void { RegisterReflectionInfo_##Name(registry);}        \
    };                                                                                                          \
    static slug::core::ReflectionUtility::Node g_reflectionRegistryNode_##Name                                  \
    {                                                                                                           \
        nullptr, nullptr, &g_reflectionRegistry_##Name                                                          \
    };                                                                                                          \
    static bool g_reflectionRegistryNode_registered_##Name =                                                    \
        (slug::core::ReflectionUtility::RegisterReflectionFactory(g_reflectionRegistryNode_##Name), true);      \
    static void RegisterReflectionInfo_##Name(slug::core::ReflectionRegistry& registry)                         \
