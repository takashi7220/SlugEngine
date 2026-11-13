using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Clang.Common
{
    public class Typedef : Declaration
    {
        public string Type { get; set; } = string.Empty;
    }
}
