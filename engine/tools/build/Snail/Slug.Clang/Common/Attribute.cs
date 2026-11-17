using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Reflection.Common
{
    public class Attribute
    {
        public string Name { get; set; } = string.Empty;

        public string Scope { get; set; } = string.Empty;

        public string Arguments { get; set; } = string.Empty;

        public bool IsVariadic { get; set; }
    }
}
