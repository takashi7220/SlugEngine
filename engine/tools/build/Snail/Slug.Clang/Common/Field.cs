using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Clang.Common
{
    public class Field : Declaration
    {
        public string Type { get; set; } = string.Empty;

        public string? InitialValue { get; set; }

        public bool IsStatic { get; set; }

        public bool IsExtern { get; set; }

        public bool IsAnonymous { get; set; }

        public bool IsBitField { get; set; }

        public int BitFieldWidth { get; set; }
    }
}
