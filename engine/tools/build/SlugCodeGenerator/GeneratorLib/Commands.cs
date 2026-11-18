using System;
using System.Collections.Generic;
using System.Text;

using CommandLine;

namespace Generator.GeneratorLib
{
    public class CommandsOptions : Snail.Core.Commands.ICommandOptions
    {
        [Option(shortName: 'i', longName: "input-dir", Required = true, HelpText = "Directory containing input headers.")]
        public string InputDir { get; set; } = string.Empty;

        [Option(shortName: 'o', longName: "output", Required = true, HelpText = "Generated reflection C++ file.")]
        public string Output { get; set; } = string.Empty;

        [Option(shortName: 'I', longName: "include-dirs", Required = true,
            HelpText = "Comma-separated include roots or directories containing public directories.", Separator = ',')]
        public IEnumerable<string> IncludeDirs { get; set; } = [];

        public string CommandName => "slug-code-generator";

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

            return true;
        }
    }
}
