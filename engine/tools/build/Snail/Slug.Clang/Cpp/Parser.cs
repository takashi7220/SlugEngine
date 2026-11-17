using CppAst;
using Snail.Reflection.Common;
using ReflectionAttribute = Snail.Reflection.Common.Attribute;
using ReflectionEnum = Snail.Reflection.Common.Enum;

namespace Snail.Reflection.Cpp
{
    public enum ReturnCode
    {
        Success = 0,
        Error = 1,
    }

    public class ParseResult
    {
        public class Item
        {
            public ReturnCode ReturnCode { get; set; } = ReturnCode.Success;
            public string SourceFile { get; set; } = string.Empty;
            public List<string> Messages { get; set; } = new List<string>();

            public Reflections Reflections { get; set; } = new Reflections();
        }

        public List<Item> Items { get; set; } = new List<Item>();
    }

    public class Parser
    {
        public struct Args
        {
            public Args()
            {
            }

            public List<string> SourceFiles { get; init; } = new List<string>();

            public List<string> Arguments { get; init; } = new List<string>();

            public List<string> IncludeDirs { get; init; } = new List<string>();
        }

        public static ParseResult Parse(Args args)
        {
            var result = new ParseResult();

            var options = new CppParserOptions
            {
                ParseMacros = true,
            };
            options.AdditionalArguments.AddRange(args.Arguments ?? new List<string>());
            options.IncludeFolders.AddRange(args.IncludeDirs ?? new List<string>());
            foreach (var sourceFile in args.SourceFiles ?? new List<string>())
            {
                var item = new ParseResult.Item();
                item.SourceFile = sourceFile;
                try
                {
                    var compilation = CppParser.ParseFile(sourceFile, options);
                    if (compilation.HasErrors)
                    {
                        item.ReturnCode = ReturnCode.Error;
                        foreach (var error in compilation.Diagnostics.Messages)
                        {
                            item.Messages.Add(error.Text);
                        }
                    }
                    else
                    {
                        AnlyzeCompilation(compilation, ref item);
                    }
                }
                catch (Exception ex)
                {
                    item.ReturnCode = ReturnCode.Error;
                    item.Messages.Add(ex.Message);
                }
                finally
                {
                    result.Items.Add(item);
                }
            }
            return result;
        }

        private static void AnlyzeCompilation(CppCompilation compilation, ref ParseResult.Item item)
        {
            item.Reflections = new Reflections
            {
                Macros = compilation.Macros.Select(AnalyzeMacro).ToList(),
                Fields = compilation.Fields.Select(AnalyzeField).ToList(),
                Properties = compilation.Properties.Select(AnalyzeProperty).ToList(),
                Functions = compilation.Functions.Select(AnalyzeFunction).ToList(),
                Attributes = AnalyzeAttributes(compilation.Attributes),
                Namespaces = compilation.Namespaces.Select(AnalyzeNamespace).ToList(),
                Classes = compilation.Classes.Select(AnalyzeClass).ToList(),
                Enums = compilation.Enums.Select(AnalyzeEnum).ToList(),
                Typedefs = compilation.Typedefs.Select(AnalyzeTypedef).ToList(),
            };
        }

        private static Namespace AnalyzeNamespace(CppNamespace cppNamespace)
        {
            return AnalyzeDeclaration(cppNamespace, new Namespace
            {
                IsInline = cppNamespace.IsInlineNamespace,
                Fields = cppNamespace.Fields.Select(AnalyzeField).ToList(),
                Properties = cppNamespace.Properties.Select(AnalyzeProperty).ToList(),
                Functions = cppNamespace.Functions.Select(AnalyzeFunction).ToList(),
                Namespaces = cppNamespace.Namespaces.Select(AnalyzeNamespace).ToList(),
                Classes = cppNamespace.Classes.Select(AnalyzeClass).ToList(),
                Enums = cppNamespace.Enums.Select(AnalyzeEnum).ToList(),
                Typedefs = cppNamespace.Typedefs.Select(AnalyzeTypedef).ToList(),
            });
        }

        private static Class AnalyzeClass(CppClass cppClass)
        {
            return AnalyzeDeclaration(cppClass, new Class
            {
                ClassKind = cppClass.ClassKind switch
                {
                    CppClassKind.Struct => ClassKind.Struct,
                    CppClassKind.Union => ClassKind.Union,
                    _ => ClassKind.Class,
                },
                IsDefinition = cppClass.IsDefinition,
                IsAnonymous = cppClass.IsAnonymous,
                IsAbstract = cppClass.IsAbstract,
                IsFinal = cppClass.IsFinal,
                BaseTypes = cppClass.BaseTypes.Select(baseType => new Class.BaseType
                {
                    Type = GetTypeName(baseType.Type),
                    ValueType = GetValueTypeName(baseType.Type),
                    Visibility = AnalyzeVisibility(baseType.Visibility),
                    IsVirtual = baseType.IsVirtual,
                }).ToList(),
                TemplateParameters = cppClass.TemplateParameters
                    .Select(parameter => parameter.ToString() ?? string.Empty).ToList(),
                TemplateArguments = cppClass.TemplateSpecializedArguments
                    .Select(argument => argument.ToString()).ToList(),
                Fields = cppClass.Fields.Select(AnalyzeField).ToList(),
                Properties = cppClass.Properties.Select(AnalyzeProperty).ToList(),
                Constructors = cppClass.Constructors.Select(AnalyzeFunction).ToList(),
                Destructors = cppClass.Destructors.Select(AnalyzeFunction).ToList(),
                Functions = cppClass.Functions.Select(AnalyzeFunction).ToList(),
                Classes = cppClass.Classes.Select(AnalyzeClass).ToList(),
                Enums = cppClass.Enums.Select(AnalyzeEnum).ToList(),
                Typedefs = cppClass.Typedefs.Select(AnalyzeTypedef).ToList(),
            });
        }

        private static Field AnalyzeField(CppField cppField)
        {
            return AnalyzeDeclaration(cppField, new Field
            {
                Type = GetTypeName(cppField.Type),
                ValueType = GetValueTypeName(cppField.Type),
                IsReadOnly = IsConstType(cppField.Type.GetCanonicalType()),
                IsReference = cppField.Type.GetCanonicalType() is CppReferenceType,
                IsArray = cppField.Type.GetCanonicalType() is CppArrayType,
                InitialValue = cppField.InitExpression?.ToString() ?? cppField.InitValue?.ToString(),
                IsStatic = cppField.StorageQualifier == CppStorageQualifier.Static,
                IsExtern = cppField.StorageQualifier == CppStorageQualifier.Extern,
                IsAnonymous = cppField.IsAnonymous,
                IsBitField = cppField.IsBitField,
                BitFieldWidth = cppField.BitFieldWidth,
            });
        }

        private static Property AnalyzeProperty(CppProperty cppProperty)
        {
            return AnalyzeDeclaration(cppProperty, new Property
            {
                Type = GetTypeName(cppProperty.Type),
                Getter = cppProperty.Getter == null ? null : AnalyzeFunction(cppProperty.Getter),
                Setter = cppProperty.Setter == null ? null : AnalyzeFunction(cppProperty.Setter),
            });
        }

        private static Function AnalyzeFunction(CppFunction cppFunction)
        {
            return AnalyzeDeclaration(cppFunction, new Function
            {
                ReturnType = GetTypeName(cppFunction.ReturnType),
                ReturnCanonicalType = GetTypeName(cppFunction.ReturnType?.GetCanonicalType()),
                ReturnValueType = GetValueTypeName(cppFunction.ReturnType),
                Parameters = cppFunction.Parameters.Select(parameter => AnalyzeDeclaration(parameter,
                    new Function.Parameter
                    {
                        Type = GetTypeName(parameter.Type),
                        CanonicalType = GetTypeName(parameter.Type.GetCanonicalType()),
                        ValueType = GetValueTypeName(parameter.Type),
                        IsMutableReference = parameter.Type.GetCanonicalType() is CppReferenceType referenceType &&
                            !IsConstType(referenceType.ElementType.GetCanonicalType()),
                        IsRValueReference = GetTypeName(parameter.Type).TrimEnd().EndsWith("&&", StringComparison.Ordinal),
                        DefaultValue = parameter.InitExpression?.ToString() ?? parameter.InitValue?.ToString(),
                    })).ToList(),
                TemplateParameters = cppFunction.TemplateParameters
                    .Select(parameter => parameter.ToString() ?? string.Empty).ToList(),
                IsConstructor = cppFunction.IsConstructor,
                IsDestructor = cppFunction.IsDestructor,
                IsStatic = cppFunction.IsStatic,
                IsExtern = cppFunction.StorageQualifier == CppStorageQualifier.Extern,
                IsConst = cppFunction.IsConst,
                IsVirtual = cppFunction.IsVirtual,
                IsPureVirtual = cppFunction.IsPureVirtual,
                IsFinal = cppFunction.IsFinal,
                IsVariadic = cppFunction.Flags.HasFlag(CppFunctionFlags.Variadic),
                IsInline = cppFunction.Flags.HasFlag(CppFunctionFlags.Inline),
                IsDefaulted = cppFunction.Flags.HasFlag(CppFunctionFlags.Defaulted),
                IsDeleted = cppFunction.Flags.HasFlag(CppFunctionFlags.Deleted),
            });
        }

        private static ReflectionEnum AnalyzeEnum(CppEnum cppEnum)
        {
            var scope = string.IsNullOrEmpty(cppEnum.Name) ? cppEnum.FullParentName : cppEnum.FullName;
            return AnalyzeDeclaration(cppEnum, new ReflectionEnum
            {
                IntegerType = GetTypeName(cppEnum.IntegerType),
                IsScoped = cppEnum.IsScoped,
                Items = cppEnum.Items.Select(enumItem => AnalyzeEnumItem(enumItem, scope)).ToList(),
            });
        }

        private static ReflectionEnum.Item AnalyzeEnumItem(CppEnumItem cppEnumItem, string scope)
        {
            var item = AnalyzeDeclaration(cppEnumItem, new ReflectionEnum.Item
            {
                Value = cppEnumItem.Value,
                ValueExpression = cppEnumItem.ValueExpression?.ToString(),
            });
            // CppAst stores enum items in a list that does not set their parent.
            item.FullName = string.IsNullOrEmpty(scope) ? item.Name : $"{scope}::{item.Name}";
            return item;
        }

        private static Typedef AnalyzeTypedef(CppTypedef cppTypedef)
        {
            return AnalyzeDeclaration(cppTypedef, new Typedef
            {
                Type = GetTypeName(cppTypedef.ElementType),
            });
        }

        private static Macro AnalyzeMacro(CppMacro cppMacro)
        {
            return AnalyzeDeclaration(cppMacro, new Macro
            {
                Value = cppMacro.Value ?? string.Empty,
                IsFunctionLike = cppMacro.Parameters != null,
                Parameters = cppMacro.Parameters?.ToList() ?? new List<string>(),
            });
        }

        private static TDeclaration AnalyzeDeclaration<TDeclaration>(CppElement cppElement, TDeclaration declaration)
            where TDeclaration : Declaration
        {
            declaration.Name = cppElement is ICppMember member ? member.Name : string.Empty;
            declaration.FullName = cppElement is CppType cppType
                ? cppType.FullName
                : string.IsNullOrEmpty(cppElement.FullParentName)
                    ? declaration.Name
                    : $"{cppElement.FullParentName}::{declaration.Name}";
            declaration.SourceFile = cppElement.SourceFile ?? string.Empty;
            declaration.Line = cppElement.Span.Start.Line;
            declaration.Column = cppElement.Span.Start.Column;
            if (cppElement is ICppDeclaration cppDeclaration)
            {
                declaration.Comment = cppDeclaration.Comment?.ToString() ?? string.Empty;
            }
            if (cppElement is ICppMemberWithVisibility memberWithVisibility)
            {
                declaration.Visibility = AnalyzeVisibility(memberWithVisibility.Visibility);
            }
            if (cppElement is ICppAttributeContainer attributeContainer)
            {
                declaration.Attributes = AnalyzeAttributes(attributeContainer.Attributes);
            }
            return declaration;
        }

        private static List<ReflectionAttribute> AnalyzeAttributes(IEnumerable<CppAttribute> attributes)
        {
            return attributes.Select(attribute => new ReflectionAttribute
            {
                Name = attribute.Name,
                Scope = attribute.Scope ?? string.Empty,
                Arguments = attribute.Arguments ?? string.Empty,
                IsVariadic = attribute.IsVariadic,
            }).ToList();
        }

        private static Visibility AnalyzeVisibility(CppVisibility visibility)
        {
            return visibility switch
            {
                CppVisibility.Public => Visibility.Public,
                CppVisibility.Protected => Visibility.Protected,
                CppVisibility.Private => Visibility.Private,
                _ => Visibility.Default,
            };
        }

        private static string GetTypeName(CppType? cppType, string declarator = "")
        {
            // CppAst's display names omit namespaces inside pointer, reference and array types.
            switch (cppType)
            {
                case null:
                    return string.Empty;
                case CppQualifiedType:
                {
                    var qualifiers = new List<string>();
                    while (cppType is CppQualifiedType qualifiedType)
                    {
                        qualifiers.Add(qualifiedType.Qualifier.ToString().ToLowerInvariant());
                        cppType = qualifiedType.ElementType;
                    }
                    var qualifier = string.Join(" ", qualifiers);
                    if (cppType is CppPointerType qualifiedPointer)
                    {
                        return GetIndirectTypeName(qualifiedPointer.ElementType, $"* {qualifier} ", declarator);
                    }
                    return $"{qualifier} {GetTypeName(cppType, declarator)}";
                }
                case CppPointerType pointerType:
                    return GetIndirectTypeName(pointerType.ElementType, "*", declarator);
                case CppReferenceType referenceType:
                    return GetIndirectTypeName(referenceType.ElementType, "&", declarator);
                case CppArrayType arrayType:
                {
                    var size = arrayType.Size < 0 ? string.Empty : arrayType.Size.ToString();
                    return GetTypeName(arrayType.ElementType, $"{declarator}[{size}]");
                }
                case CppFunctionType functionType:
                {
                    var parameters = string.Join(", ", functionType.Parameters
                        .Select(parameter => GetTypeName(parameter.Type)));
                    return GetTypeName(functionType.ReturnType, $"{declarator}({parameters})");
                }
                default:
                    return $"{cppType.FullName}{declarator}";
            }
        }

        private static bool IsConstType(CppType cppType)
        {
            while (cppType is CppQualifiedType qualifiedType)
            {
                if (qualifiedType.Qualifier == CppTypeQualifier.Const)
                {
                    return true;
                }
                cppType = qualifiedType.ElementType;
            }
            return false;
        }

        private static string GetValueTypeName(CppType? cppType)
        {
            cppType = cppType?.GetCanonicalType();
            while (cppType is CppQualifiedType or CppReferenceType)
            {
                cppType = ((CppTypeWithElementType)cppType).ElementType.GetCanonicalType();
            }
            return GetTypeName(cppType);
        }

        private static string GetIndirectTypeName(CppType elementType, string indirection, string declarator)
        {
            declarator = $"{indirection}{declarator}".TrimEnd();
            if (elementType is CppArrayType or CppFunctionType)
            {
                declarator = $"({declarator})";
            }
            return GetTypeName(elementType, declarator);
        }
    }
}
