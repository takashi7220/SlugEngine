using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Reflection.Common
{
    public class Reflections
    {
        public List<Macro> Macros { get; set; } = new List<Macro>();

        public List<Field> Fields { get; set; } = new List<Field>();

        public List<Property> Properties { get; set; } = new List<Property>();

        public List<Function> Functions { get; set; } = new List<Function>();

        public List<Attribute> Attributes { get; set; } = new List<Attribute>();

        public List<Namespace> Namespaces { get; set; } = new List<Namespace>();

        public List<Class> Classes { get; set; } = new List<Class>();

        public List<Enum> Enums { get; set; } = new List<Enum>();

        public List<Typedef> Typedefs { get; set; } = new List<Typedef>();

    }
}
