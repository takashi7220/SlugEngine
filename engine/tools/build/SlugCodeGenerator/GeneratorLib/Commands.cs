using System;
using System.Collections.Generic;
using System.Text;


using CommandLine;

namespace Generator.GeneratorLib
{
    public class CommandsOptions : Snail.Core.Commands.ICommandOptions
    {
        [Option(shortName: 'i', longName: "input-dir", Required = true, HelpText = "The directory containing the file to be analyzed")]
        public string InputDir { get; set; } = string.Empty;

        [Option(shortName: 'o', longName: "output", Required = true, HelpText = "Output destination for the generated code")]
        public string Output { get; set; } = string.Empty;

        [Option(shortName: 'I', longName: "include-dirs", Required = true, HelpText = "The directory containing the file to be included", Separator = ',')]
        public IEnumerable<string> IncludeDirs { get; set; } = [];

        public string CommandName => "slug-code-generator";

        public List<string> TargetFiles { get; set; } = new List<string>();

        public List<string> Includes { get; set; } = new List<string>();


        public bool ParseArguments(string[] args)
        {
            var parseResult = Parser.Default.ParseArguments<CommandsOptions>(args);
            if (parseResult.Tag == ParserResultType.NotParsed)
            {
                return false;
            }

            InputDir = parseResult.Value.InputDir;
            Output = parseResult.Value.Output;
            IncludeDirs = parseResult.Value.IncludeDirs;
            Initilaize();
            return true;
        }

        private void Initilaize()
        {
            var inputDirectory = Path.GetFullPath(InputDir);
            var includeDirs = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (var includeDir in IncludeDirs)
            {
                var directory = Path.GetFullPath(includeDir);
                includeDirs.Add(directory);
                includeDirs.UnionWith(Directory.GetDirectories(directory, "public", SearchOption.AllDirectories));
            }

            var files = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (var file in Directory.GetFiles(inputDirectory, "*.hpp", SearchOption.AllDirectories)
                .OrderBy(file => file, StringComparer.Ordinal))
            {
                var source = File.ReadAllText(file);
                if (source.Contains("SLUG_CODE_GENERATE"))
                {
                    files.Add(file);
                }
            }

            TargetFiles = files.ToList();
            Includes = includeDirs.ToList();
        }
    }
}
