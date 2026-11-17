namespace Snail.Reflection.Common
{
    public enum Visibility
    {
        Default,
        Public,
        Protected,
        Private,
    }

    public abstract class Declaration
    {
        public string Name { get; set; } = string.Empty;

        public string FullName { get; set; } = string.Empty;

        public string SourceFile { get; set; } = string.Empty;

        public int Line { get; set; }

        public int Column { get; set; }

        public string Comment { get; set; } = string.Empty;

        public Visibility Visibility { get; set; } = Visibility.Default;

        public List<Attribute> Attributes { get; set; } = new List<Attribute>();
    }
}
