using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Clang.Common
{
    public class Macro : Declaration
    {
        public string Value { get; set; } = string.Empty;

        public bool IsFunctionLike { get; set; }

        public List<string> Parameters { get; set; } = new List<string>();
    }
}
