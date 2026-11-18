using System;
using System.Collections.Generic;
using System.Text;

using CommandLine;

namespace Generator.GeneratorLib.Register
{
    internal class Commands : IRegister
    {
        public string ClassName { get; set; } = string.Empty;

        public IEnumerable<string> GenerateCode()
        {
            var code = new List<string>();
            code.Add($"SLUG_REGISTER_COMMAND({ClassName})"); ;
            return code;
        }
    }
}
