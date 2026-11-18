using System;
using System.Collections.Generic;
using System.Text;
using Snail.Reflection.Common;

using Generator.GeneratorLib.Register;

namespace Generator.GeneratorLib
{
    public class Generator
    {
        internal List<string> Includes { get; set; } = new List<string>();

        internal string Namespace { get; set; } = string.Empty;

        internal List<IRegister> Registers { get; } = new List<IRegister>();

        public void BuildCode(string Namespace, Snail.Reflection.Common.Reflections reflections)
        {
            this.Namespace = Namespace;
            Includes.Clear();
            Registers.Clear();

            var classes = new List<(Class Declaration, string FullName)>();
            CollectClasses(reflections.Classes, string.Empty, classes);
            CollectNamespaces(reflections.Namespaces, string.Empty, classes);

            var includedFiles = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            var registeredTypes = new HashSet<(string Kind, string FullName)>();
            foreach (var source in classes.Where(item => !string.IsNullOrEmpty(item.Declaration.SourceFile))
                .GroupBy(item => item.Declaration.SourceFile, StringComparer.OrdinalIgnoreCase))
            {
                var declarations = source.OrderBy(item => item.Declaration.Line)
                    .ThenBy(item => item.Declaration.Column).ToList();
                foreach (var directive in GenerationDirective.Read(source.Key))
                {
                    // Match source locations as well as names to exclude declarations removed by the preprocessor.
                    var target = declarations.FirstOrDefault(item => item.Declaration.Line == directive.Line &&
                        item.Declaration.Column == directive.Column);
                    if (target.Declaration == null)
                    {
                        continue;
                    }
                    if (directive.TypeName != target.Declaration.Name && directive.TypeName != target.FullName)
                    {
                        continue;
                    }
                    var declaration = target.Declaration;
                    if (!declaration.IsDefinition || declaration.IsAnonymous ||
                        declaration.ClassKind == ClassKind.Union || declaration.TemplateParameters.Count != 0 ||
                        !registeredTypes.Add((directive.Kind, target.FullName)))
                    {
                        continue;
                    }

                    IRegister register;
                    switch (directive.Kind)
                    {
                        case "REFLECTION":
                            register = BuildReflection(declaration, target.FullName);
                            if (includedFiles.Add("core/reflection/Reflection.hpp"))
                            {
                                Includes.Add("core/reflection/Reflection.hpp");
                            }
                            break;
                        case "COMPONENT":
                            register = new Components { ClassName = target.FullName };
                            break;
                        case "COMMAND":
                            register = new Commands { ClassName = target.FullName };
                            break;
                        default:
                            continue;
                    }
                    var include = source.Key.Replace('\\', '/');
                    if (includedFiles.Add(include))
                    {
                        Includes.Add(include);
                    }
                    Registers.Add(register);
                }
            }
        }

        private static void CollectNamespaces(IEnumerable<Snail.Reflection.Common.Namespace> namespaces,
            string parentName, List<(Class Declaration, string FullName)> classes)
        {
            foreach (var declaration in namespaces)
            {
                var fullName = GetFullName(declaration, parentName);
                CollectClasses(declaration.Classes, fullName, classes);
                CollectNamespaces(declaration.Namespaces, fullName, classes);
            }
        }

        private static void CollectClasses(IEnumerable<Class> declarations, string parentName,
            List<(Class Declaration, string FullName)> classes)
        {
            foreach (var declaration in declarations)
            {
                if (declaration.IsAnonymous || string.IsNullOrEmpty(declaration.Name) ||
                    declaration.TemplateParameters.Count != 0)
                {
                    continue;
                }
                var fullName = GetFullName(declaration, parentName);
                classes.Add((declaration, fullName));
                CollectClasses(declaration.Classes, fullName, classes);
            }
        }

        private static string GetFullName(Declaration declaration, string parentName)
        {
            if (!string.IsNullOrEmpty(declaration.FullName))
            {
                return declaration.FullName.TrimStart(':');
            }
            return string.IsNullOrEmpty(parentName) ? declaration.Name : $"{parentName}::{declaration.Name}";
        }

        private static Reflection BuildReflection(Class declaration, string fullName)
        {
            var scopeEnd = fullName.LastIndexOf("::", StringComparison.Ordinal);
            var reflection = new Reflection
            {
                ClassName = declaration.Name,
                Namespace = scopeEnd < 0 ? string.Empty : fullName.Substring(0, scopeEnd),
            };
            if (!declaration.IsAbstract)
            {
                foreach (var constructor in declaration.Constructors.Where(function =>
                    IsPublic(function, declaration) && IsSupportedFunction(function)))
                {
                    var registration = new Reflection.Constructor();
                    registration.ArgumentTypes.AddRange(constructor.Parameters.Select(parameter => parameter.Type));
                    reflection.Constructors.Add(registration);
                }
            }
            foreach (var field in declaration.Fields.Where(field => IsPublic(field, declaration) &&
                !field.IsStatic && !field.IsReadOnly && !field.IsReference && !field.IsArray &&
                !field.IsBitField && !field.IsAnonymous && !string.IsNullOrEmpty(field.Name)))
            {
                reflection.Properties.Add(new Reflection.Property(field.Name, field.Name));
            }
            foreach (var property in declaration.Properties.Where(property => IsPublic(property, declaration)))
            {
                if (property.Getter == null || property.Setter == null ||
                    !IsPublic(property.Getter, declaration) || !IsPublic(property.Setter, declaration) ||
                    !IsSupportedFunction(property.Getter) || !IsSupportedFunction(property.Setter))
                {
                    continue;
                }
                reflection.Properties.Add(new Reflection.Property(property.Name, property.Name)
                {
                    UseGetterSetter = true,
                    GetterName = property.Getter.Name,
                    SetterName = property.Setter.Name,
                });
            }
            foreach (var method in declaration.Functions.Where(function => IsPublic(function, declaration) &&
                IsSupportedFunction(function) && !function.IsConstructor && !function.IsDestructor &&
                function.Name != "GetReflectionMarker" && !function.Name.StartsWith("operator", StringComparison.Ordinal)))
            {
                reflection.Methods.Add(new Reflection.Method(method.Name, method.Name));
            }
            return reflection;
        }

        private static bool IsPublic(Declaration declaration, Class owner)
        {
            return declaration.Visibility == Visibility.Public ||
                (declaration.Visibility == Visibility.Default && owner.ClassKind == ClassKind.Struct);
        }

        private static bool IsSupportedFunction(Function function)
        {
            return !function.IsDeleted && !function.IsStatic && !function.IsVariadic &&
                function.TemplateParameters.Count == 0;
        }

        public string GenerateCode()
        {
            var code = new StringBuilder();
            foreach (var include in Includes)
            {
                code.AppendLine($"#include \"{include}\"");
            }
            code.AppendLine($"namespace {Namespace}");
            code.AppendLine("{");
            {
                foreach (var register in Registers)
                {
                    foreach (var line in register.GenerateCode())
                    {
                        code.AppendLine(line);
                    }
                }
            }
            code.AppendLine("}");
            return code.ToString();
        }
    }
}
