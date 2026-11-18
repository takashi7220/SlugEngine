using System;
using System.Collections.Generic;
using System.Text;

namespace Generator.GeneratorLib.Register
{
    internal interface IRegister
    {
        public IEnumerable<string> GenerateCode();
    }
}
