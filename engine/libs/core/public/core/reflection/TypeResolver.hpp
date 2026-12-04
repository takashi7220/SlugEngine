#pragma once

#include "core/debug/Exception.hpp"
#include "core/TypeConcept.hpp"
#include "core/reflection/Attribute.hpp"

#define SLUG_DECLARE_REFLECTION_TYPE_RESOLVER(type)                   \
    const slug::core::Type& ResolveType(slug::core::TypeTag<type>);   \

namespace slug::core
{

class Type;

template<typename T>
struct TypeTag
{
};

template<typename T>
const Type& ResolveType(TypeTag<T>)
{
    static_assert(sizeof(T) == 0, "TypeResolver<T> is not specialized for this type.");
    SLUG_THROW_EXCEPTION("Unreachable");
}

template<typename T>
struct TypeResolver
{
    static const Type& Get()
    {
        return ResolveType(TypeTag<T>{});
    }
};

template<typename T>
inline const Type& TypeOf()
{
    return TypeResolver<remove_cvref_t<T>>::Get();
}

template<typename T>
static const Type* ResolveTypePtr()
{
    return &TypeOf<T>();
}

}

