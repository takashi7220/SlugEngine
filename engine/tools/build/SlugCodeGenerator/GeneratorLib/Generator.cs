using System;
using System.Collections.Generic;
using System.Text;
using Snail.Reflection.Common;

using Generator.GeneratorLib.Register;

namespace Generator.GeneratorLib
{
    public class Generator
    {
        internal List<string> Includes { get; set; } = new List<string>();

        internal string Namespace { get; set; } = string.Empty;

        internal List<IRegister> Registers { get; } = new List<IRegister>();

        public void BuildCode(string Namespace, Snail.Reflection.Common.Reflections reflections)
        {
             
        }

        public void BuildCommand()
        {

        }

        public void BuildReflection()
        {

        }

        public void BuildComponent()
        {

        }
    }
}
