using System;
using System.Collections.Generic;
using System.Text;

namespace Snail.Reflection.Common
{
    public class Enum : Declaration
    {
        public class Item : Declaration
        {
            public long Value { get; set; }

            public string? ValueExpression { get; set; }
        }

        public string IntegerType { get; set; } = string.Empty;

        public bool IsScoped { get; set; }

        public List<Item> Items { get; set; } = new List<Item>();
    }
}
