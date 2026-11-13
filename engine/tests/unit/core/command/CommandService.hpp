#pragma once
#include "core/command/CommandService.hpp"

struct TestCommandAOptions : slug::core::TCommandOptionsBase<TestCommandAOptions>
{
    slug::core::String inputFile {};
    slug::core::String outputDir {};
    bool triangulate { false };
    float scale { 0.0f };
    int32_t maxVertices { 0 };
    slug::core::TVector<slug::core::String> includeDirs {};

    TestCommandAOptions()
    {
        Initialize();
    }

    void RegisterDescriptorAll() override
    {
        SLUG_COMMAND_OPTIONS_REGISTER(TestCommandAOptions, slug::core::String, inputFile, "input_file", 'i', true, true, false, "input file path");
        SLUG_COMMAND_OPTIONS_REGISTER(TestCommandAOptions, slug::core::String, outputDir, "output_dir", 'o', false, true, false, "Output directory path");
        SLUG_COMMAND_OPTIONS_REGISTER(TestCommandAOptions, bool, triangulate, "triangulate", 't', false, false, false, "Triangulate the mesh");
        SLUG_COMMAND_OPTIONS_REGISTER(TestCommandAOptions, float, scale, "scale", 's', false, true, false, "Scale factor for the mesh");
        SLUG_COMMAND_OPTIONS_REGISTER(TestCommandAOptions, int32_t, maxVertices, "max_vertices", 'm', false, true, false, "Maximum number of vertices");
        SLUG_COMMAND_OPTIONS_REGISTER(TestCommandAOptions, slug::core::TVector<slug::core::String>, includeDirs, "include_dirs", 'I', false, true, true, "Include directories for additional resources");
    }
};


class TestCommandA : public slug::core::CommandBase<TestCommandAOptions>
{
public:
    SLUG_DECLARE_COMMAND(TestCommandA)

        bool Execute(slug::core::ServiceProvider& serviceProvider, const TestCommandAOptions& options) override
    {
        return true;
    }

    void OnError(const slug::core::CommandParser::ParseResult& result) override
    {
    }
};

struct TestCommandBOptions : slug::core::TCommandOptionsBase<TestCommandBOptions>
{
    bool verbose { false };

    TestCommandBOptions()
    {
        Initialize();
    }

    void RegisterDescriptorAll() override
    {
        SLUG_COMMAND_OPTIONS_REGISTER(TestCommandBOptions, bool, verbose, "verbose", 'v', false, false, false, "Verbose output");
    }
};

// 必須オプションなし。SLUG_AUTO_REGISTER_COMMAND で自動登録。
class TestCommandB : public slug::core::CommandBase<TestCommandBOptions>
{
public:
    SLUG_DECLARE_COMMAND(TestCommandB);

    bool Execute(slug::core::ServiceProvider& serviceProvider, const TestCommandBOptions& options) override
    {
        return true;
    }

    void OnError(const slug::core::CommandParser::ParseResult& result) override
    {
    }
};

// 手動登録テスト用。自動登録しない。
class TestCommandC : public slug::core::CommandBase<TestCommandBOptions>
{
public:
    bool Execute(slug::core::ServiceProvider& serviceProvider, const TestCommandBOptions& options) override
    {
        return true;
    }

    void OnError(const slug::core::CommandParser::ParseResult& result) override
    {
    }
};
