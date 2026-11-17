using System;
using System.Collections.Generic;
using System.Text;

namespace SlugCodeGenerator.Register
{
    internal class Generator
    {
        public List<string> Includes { get; set; } = new List<string>();

        public string Namespace { get; set; } = string.Empty;

        public List<IRegister> Registers { get; } = new List<IRegister>();

        public void BuildCode(string Namespace, Snail.Reflection.Common.Reflections reflections)
        {
            this.Namespace = Namespace;

        }

        public string GenerateCode()
        {
            var code = new StringBuilder();
            foreach (var include in Includes)
            {
                code.AppendLine($"#include \"{include}\"");
            }
            code.AppendLine($"namespace {Namespace}");
            code.AppendLine("{");
            {
                foreach (var register in Registers)
                {
                    foreach (var line in register.GenerateCode())
                    {
                        code.AppendLine(line);
                    }
                }
            }
            code.AppendLine("}");
            return code.ToString();
        }
    }
}
