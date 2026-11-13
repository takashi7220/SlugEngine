#include "core/reflection/Attribute.hpp"

#include <gtest/gtest.h>

using namespace slug::core;

namespace
{

class TestAttribute final : public IAttribute
{
public:
    SLUG_DECLARE_SOBJECT_TYPEINFO(TestAttribute, IAttribute)

    TestAttribute() noexcept = default;
    TestAttribute(const TestAttribute&) = delete;
    TestAttribute(TestAttribute&&) = delete;
    TestAttribute& operator=(const TestAttribute&) = delete;
    TestAttribute& operator=(TestAttribute&&) = delete;
    ~TestAttribute() noexcept override = default;
};

TEST(CustomAttributeListTest, EmptyListHasNoAttribute)
{
    CustomAttributeList attributes;

    EXPECT_FALSE(attributes.HasAttribute<PropertyDescriptor>());
    EXPECT_EQ(attributes.GetAttribute<PropertyDescriptor>(), nullptr);
}

TEST(CustomAttributeListTest, FindsMatchingAttributeAmongDifferentTypes)
{
    CustomAttributeList attributes;
    const IAttributePtr other = MakeReference<TestAttribute>();
    const auto descriptor = MakeReference<PropertyDescriptor>();
    attributes.AddAttribute(other);
    attributes.AddAttribute(IAttributePtr(descriptor));
    const CustomAttributeList& constAttributes = attributes;

    EXPECT_TRUE(constAttributes.HasAttribute<TestAttribute>());
    EXPECT_TRUE(constAttributes.HasAttribute<PropertyDescriptor>());
    EXPECT_EQ(attributes.GetAttribute<TestAttribute>(), other.get());
    EXPECT_EQ(attributes.GetAttribute<PropertyDescriptor>(), descriptor.get());
}

TEST(CustomAttributeListTest, RejectsMissingAttributeType)
{
    CustomAttributeList attributes;
    const IAttributePtr other = MakeReference<TestAttribute>();
    attributes.AddAttribute(other);

    EXPECT_FALSE(attributes.HasAttribute<PropertyDescriptor>());
    EXPECT_EQ(attributes.GetAttribute<PropertyDescriptor>(), nullptr);
}

}
