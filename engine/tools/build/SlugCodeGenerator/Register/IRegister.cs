using System;
using System.Collections.Generic;
using System.Text;

namespace SlugCodeGenerator.Register
{
    internal interface IRegister
    {
        public IEnumerable<string> GenerateCode();
    }
}
