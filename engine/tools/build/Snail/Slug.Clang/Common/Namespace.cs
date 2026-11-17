using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Reflection.Common
{
    public class Namespace : Declaration
    {
        public bool IsInline { get; set; }

        public List<Field> Fields { get; set; } = new List<Field>();

        public List<Property> Properties { get; set; } = new List<Property>();

        public List<Function> Functions { get; set; } = new List<Function>();

        public List<Namespace> Namespaces { get; set; } = new List<Namespace>();

        public List<Class> Classes { get; set; } = new List<Class>();

        public List<Enum> Enums { get; set; } = new List<Enum>();

        public List<Typedef> Typedefs { get; set; } = new List<Typedef>();
    }
}
