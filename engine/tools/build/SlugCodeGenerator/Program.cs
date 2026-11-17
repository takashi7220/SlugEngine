using SlugCodeGenerator;
using Snail.Reflection.Cpp;

internal static class Program
{
    private static int Main(string[] args)
    {
        var options = new CommandsOptions();
        if (!options.ParseArguments(args))
        {
            return args.Contains("--help") || args.Contains("--version") ? 0 : 1;
        }
        try
        {
            var files = new List<string>();
            var inputDirectory = Path.GetFullPath(options.InputDir);
            var includeDirs = new HashSet<string>(StringComparer.OrdinalIgnoreCase) { inputDirectory };
            foreach (var includeDir in options.IncludeDirs)
            {
                var directory = Path.GetFullPath(includeDir);
                includeDirs.Add(directory);
                includeDirs.UnionWith(Directory.GetDirectories(directory, "public", SearchOption.AllDirectories));
            }

            foreach (var file in Directory.GetFiles(inputDirectory, "*.hpp", SearchOption.AllDirectories)
                .OrderBy(file => file, StringComparer.Ordinal))
            {
                var source = File.ReadAllText(file);
                if (source.Contains("SLUG_CODE_GENERATE"))
                {
                    files.Add(file);
                }
            }

            var parserArgs = new Parser.Args();
            parserArgs.IncludeDirs.AddRange(includeDirs);
            parserArgs.Arguments.Add("-std=c++20");
            parserArgs.Arguments.Add("-DSLUG_USE_STL");
            parserArgs.SourceFiles.AddRange(files);
            var parseResult = Parser.Parse(parserArgs);
            var result = ReflectionGenerator.Generate(parseResult, options.Output);
            foreach (var message in result.Messages)
            {
                Console.Error.WriteLine(message);
            }
            if (result.ReturnCode != ReturnCode.Success)
            {
                return 1;
            }
            Console.WriteLine($"Generated {result.TypeCount} reflection types: {result.OutputFile}");
            return 0;
        }
        catch (Exception exception)
        {
            Console.Error.WriteLine(exception.Message);
            return 1;
        }
    }
}
