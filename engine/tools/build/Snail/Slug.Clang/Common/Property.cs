using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Reflection.Common
{
    public class Property : Declaration
    {
        public string Type { get; set; } = string.Empty;

        public Function? Getter { get; set; }

        public Function? Setter { get; set; }
    }
}
