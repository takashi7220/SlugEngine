using Generator.GeneratorLib;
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

            var parserArgs = new Parser.Args();
            parserArgs.IncludeDirs.AddRange(options.Includes);
            parserArgs.Arguments.Add("-std=c++20");
            parserArgs.Arguments.Add("-DSLUG_USE_STL");
            parserArgs.SourceFiles.AddRange(options.TargetFiles);
            var parseResult = Parser.Parse(parserArgs);



            return 0;
        }
        catch (Exception exception)
        {
            Console.Error.WriteLine(exception.Message);
            return 1;
        }
    }
}
