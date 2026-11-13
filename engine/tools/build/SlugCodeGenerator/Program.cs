using System.Runtime.InteropServices;

using SlugCodeGenerator;

internal static class Program
{
    private static void Main(string[] args)
    {
        CommandsOptions options = new CommandsOptions();
        if (options.ParseArguments(args))
        {
            var files = new List<string>();
            var includeDirs = new List<string>();
            foreach (var includeDir in options.IncludeDirs)
            {
                Directory.GetDirectories(includeDir, "public", SearchOption.AllDirectories).ToList().ForEach(d => includeDirs.Add(d));
            }

            foreach (var file in Directory.GetFiles(options.InputDir, "*.hpp", SearchOption.AllDirectories))
            {
                var source = File.ReadAllText(file);
                if (source.Contains("SLUG_CODE_GENERATE"))
                {
                    files.Add(file);
                }
            }

            var parserArgs = new Snail.Clang.Cpp.Parser.Args();
            parserArgs.IncludeDirs.AddRange(includeDirs);
            parserArgs.Arguments.Add("-std=c++20");
            parserArgs.Arguments.Add("-DSLUG_USE_STL");
            parserArgs.SourceFiles.AddRange(files);
            var result = Snail.Clang.Cpp.Parser.Parse(parserArgs);


        }
    }
}
