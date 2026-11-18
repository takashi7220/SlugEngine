using System;
using System.Collections.Generic;
using System.Text;

namespace Generator.GeneratorLib.Register
{
    internal class Reflection : IRegister
    {
        public struct Property
        {
            public string Name { get; set; }

            public string MemberName { get; set; }

            public bool UseGetterSetter { get; set; }

            public string GetterName { get; set; }

            public string SetterName { get; set; }

            public Property(string name, string memberName)
            {
                Name = name;
                MemberName = memberName;
                UseGetterSetter = false;
                GetterName = string.Empty;
                SetterName = string.Empty;
            }

            public string GenerateCode(string className)
            {
                if (UseGetterSetter)
                {
                    return $"property(\"{Name}\", &{className}::{GetterName}, &{className}::{SetterName})";
                }
                else
                {
                    return $"Property(\"{Name}\", &{className}::{MemberName})";
                }
            }
        }

        public struct Method
        {
            public string Name { get; set; }
            public string MethodName { get; set; }

            public Method(string name, string methodName)
            {
                Name = name;
                MethodName = methodName;
            }

            public string GenerateCode(string className)
            {
                return $"method(\"{Name}\", &{className}::{MethodName})";
            }
        }

        public struct Constructor
        {
            public List<string> ArgumentTypes { get; set; }

            public Constructor()
            {
                ArgumentTypes = new List<string>();
            }

            public string GenerateCode(string className)
            {
                return $"constructor<{string.Join(", ", ArgumentTypes)}>()";
            }
        }

        public string ClassName { get; set; } = string.Empty;

        public string Namespace { get; set; } = string.Empty;

        public List<Constructor> Constructors { get; } = new List<Constructor>();

        public List<Property> Properties { get; } = new List<Property>();

        public List<Method> Methods { get; } = new List<Method>();

        public IEnumerable<string> GenerateCode()
        {
            var code = new List<string>();
            code.Add($"SLUG_REGISTER_REFLECTION({Namespace}::{ClassName}, {ClassName})");
            code.Add("{");
            code.Add($"    slug::core::Type& t = registry.RegisterType<{ClassName}>(\"{ClassName}\")");
            code.Add($"    slug::core::TypeRegister<{ClassName}>(t)");
            foreach (var constructor in Constructors)
            {
                code.Add($"        .{constructor.GenerateCode(ClassName)}");
            }
            foreach (var property in Properties)
            {
                code.Add($"        .{property.GenerateCode(ClassName)}");
            }
            foreach (var method in Methods)
            {
                code.Add($"        .{method.GenerateCode(ClassName)}");
            }
            code.Add("}");
            return code;
        }
    }
}
