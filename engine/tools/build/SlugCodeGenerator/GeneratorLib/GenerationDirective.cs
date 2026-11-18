using System.Text.RegularExpressions;

namespace Generator.GeneratorLib
{
    internal readonly record struct GenerationDirective(string Kind, string TypeName, int Line, int Column)
    {
        public static IEnumerable<GenerationDirective> Read(string sourceFile)
        {
            var source = File.ReadAllText(sourceFile);
            // Keep offsets intact so directives can be matched against the parser's declaration locations.
            var code = Regex.Replace(source,
                "(?m)^[ \\t]*#(?:\\\\\\r?\\n|[^\\r\\n])*|" +
                "//(?:\\\\\\r?\\n|[^\\r\\n])*|/\\*[\\s\\S]*?\\*/|" +
                "(?:u8|u|U|L)?R\"(?<delimiter>[^ ()\\\\\\t\\r\\n]{0,16})\\([\\s\\S]*?\\)\\k<delimiter>\"|" +
                "(?:u8|u|U|L)?\"(?:\\\\[\\s\\S]|[^\"\\\\])*\"|" +
                @"\b[0-9][0-9A-Za-z_.]*(?:'[0-9A-Za-z_]+)+|" +
                "(?:u8|u|U|L)?'(?:\\\\[\\s\\S]|[^'\\\\])*'",
                match => new string(match.Value.Select(character => character is '\r' or '\n' ? character : ' ').ToArray()));

            var containers = Regex.Matches(code,
                @"\bSLUG_CODE_GENERATE\s*\((?<body>(?:[^()]|\((?<depth>)|\)(?<-depth>))*)(?(depth)(?!))\)");
            var declarationPattern = new Regex(@"\b(?:class|struct|union)\b");
            foreach (Match container in containers)
            {
                var declaration = declarationPattern.Match(code, container.Index + container.Length);
                if (!declaration.Success)
                {
                    continue;
                }
                var declarationOffset = declaration.Index;
                var line = code.AsSpan(0, declarationOffset).Count('\n') + 1;
                var column = declarationOffset - code.LastIndexOf('\n', declarationOffset);
                foreach (Match target in Regex.Matches(container.Groups["body"].Value,
                    @"\bSLUG_GENERATE_(?<kind>REFLECTION|COMPONENT|COMMAND)\s*\(\s*" +
                    @"(?<type>(?:::)?[A-Za-z_]\w*(?:\s*::\s*[A-Za-z_]\w*)*)\s*\)"))
                {
                    var typeName = Regex.Replace(target.Groups["type"].Value, @"\s+", string.Empty).TrimStart(':');
                    yield return new GenerationDirective(target.Groups["kind"].Value, typeName,
                        line, column);
                }
            }
        }
    }
}
