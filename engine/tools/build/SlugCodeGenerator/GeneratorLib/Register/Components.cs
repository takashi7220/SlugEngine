using System;
using System.Collections.Generic;
using System.Text;

namespace Generator.GeneratorLib.Register
{
    internal class Components : IRegister
    {
        public string ClassName { get; set; } = string.Empty;

        public IEnumerable<string> GenerateCode()
        {
            var code = new List<string>();
            code.Add($"SLUG_REGISTER_COMPONENT({ClassName})");
            return code;
        }
    }
}
