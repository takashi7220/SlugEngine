using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Reflection.Common
{
    public class Field : Declaration
    {
        public string Type { get; set; } = string.Empty;

        public string ValueType { get; set; } = string.Empty;

        public bool IsReadOnly { get; set; }

        public bool IsReference { get; set; }

        public bool IsArray { get; set; }

        public string? InitialValue { get; set; }

        public bool IsStatic { get; set; }

        public bool IsExtern { get; set; }

        public bool IsAnonymous { get; set; }

        public bool IsBitField { get; set; }

        public int BitFieldWidth { get; set; }
    }
}
