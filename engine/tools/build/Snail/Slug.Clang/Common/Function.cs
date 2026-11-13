using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Clang.Common
{
    public class Function : Declaration
    {
        public class Parameter : Declaration
        {
            public string Type { get; set; } = string.Empty;

            public string? DefaultValue { get; set; }
        }

        public string ReturnType { get; set; } = string.Empty;

        public List<Parameter> Parameters { get; set; } = new List<Parameter>();

        public List<string> TemplateParameters { get; set; } = new List<string>();

        public bool IsConstructor { get; set; }

        public bool IsDestructor { get; set; }

        public bool IsStatic { get; set; }

        public bool IsExtern { get; set; }

        public bool IsConst { get; set; }

        public bool IsVirtual { get; set; }

        public bool IsPureVirtual { get; set; }

        public bool IsFinal { get; set; }

        public bool IsVariadic { get; set; }

        public bool IsInline { get; set; }

        public bool IsDefaulted { get; set; }

        public bool IsDeleted { get; set; }
    }
}
