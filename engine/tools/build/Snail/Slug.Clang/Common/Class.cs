using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Reflection.Common
{
    public enum ClassKind
    {
        Class,
        Struct,
        Union,
    }

    public class Class : Declaration
    {
        public class BaseType
        {
            public string Type { get; set; } = string.Empty;

            public string ValueType { get; set; } = string.Empty;

            public Visibility Visibility { get; set; } = Visibility.Default;

            public bool IsVirtual { get; set; }
        }

        public ClassKind ClassKind { get; set; } = ClassKind.Class;

        public bool IsDefinition { get; set; }

        public bool IsAnonymous { get; set; }

        public bool IsAbstract { get; set; }

        public bool IsFinal { get; set; }

        public List<BaseType> BaseTypes { get; set; } = new List<BaseType>();

        public List<string> TemplateParameters { get; set; } = new List<string>();

        public List<string> TemplateArguments { get; set; } = new List<string>();

        public List<Field> Fields { get; set; } = new List<Field>();

        public List<Property> Properties { get; set; } = new List<Property>();

        public List<Function> Constructors { get; set; } = new List<Function>();

        public List<Function> Destructors { get; set; } = new List<Function>();

        public List<Function> Functions { get; set; } = new List<Function>();

        public List<Class> Classes { get; set; } = new List<Class>();

        public List<Enum> Enums { get; set; } = new List<Enum>();

        public List<Typedef> Typedefs { get; set; } = new List<Typedef>();
    }
}
