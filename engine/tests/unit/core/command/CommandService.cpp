#include <gtest/gtest.h>
#include "core/command/CommandService.hpp"
#include "command/CommandService.hpp"

using namespace slug::core;

namespace
{

TVector<String> MakeArgs(std::initializer_list<const char*> list)
{
    TVector<String> args;
    for (const char* s : list)
        args.push_back(String(s));
    return args;
}

TReferencePtr<CommandService> MakeCommandService()
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    return provider.GetService<CommandService>();
}

}

SLUG_REGISTER_COMMAND(TestCommandA)
SLUG_REGISTER_COMMAND(TestCommandB)

// -------------------------------------------------------------------
// 自動登録
// -------------------------------------------------------------------

TEST(CommandService, AutoRegister_CommandExists)
{
    auto service = MakeCommandService();

    EXPECT_NE(service->GetCommand(SLUG_NAMEOF(TestCommandA)), nullptr);
    EXPECT_NE(service->GetCommand(SLUG_NAMEOF(TestCommandB)), nullptr);
}

TEST(CommandService, AutoRegister_UnknownCommand_ReturnsNull)
{
    auto service = MakeCommandService();

    EXPECT_EQ(service->GetCommand("unknown_command"), nullptr);
}

// -------------------------------------------------------------------
// 手動登録
// -------------------------------------------------------------------

TEST(CommandService, ManualRegister_CommandExists)
{
    auto service = MakeCommandService();
    service->RegisterCommand("TestCommandC", MakeReference<TestCommandC>());

    EXPECT_NE(service->GetCommand("TestCommandC"), nullptr);
}

TEST(CommandService, ManualRegister_Overwrite_UpdatesCommand)
{
    auto service = MakeCommandService();
    TReferencePtr<ICommand> cmdFirst  = MakeReference<TestCommandC>();
    TReferencePtr<ICommand> cmdSecond = MakeReference<TestCommandC>();
    service->RegisterCommand("TestCommandC", cmdFirst);
    service->RegisterCommand("TestCommandC", cmdSecond);

    EXPECT_EQ(service->GetCommand("TestCommandC"), cmdSecond);
}

// -------------------------------------------------------------------
// 登録解除
// -------------------------------------------------------------------

TEST(CommandService, UnregisterCommand_CommandNotFound)
{
    auto service = MakeCommandService();
    service->UnregisterCommand(SLUG_NAMEOF(TestCommandA));

    EXPECT_EQ(service->GetCommand(SLUG_NAMEOF(TestCommandA)), nullptr);
}

TEST(CommandService, UnregisterCommand_OtherCommandsUnaffected)
{
    auto service = MakeCommandService();
    service->UnregisterCommand(SLUG_NAMEOF(TestCommandA));

    EXPECT_NE(service->GetCommand(SLUG_NAMEOF(TestCommandB)), nullptr);
}

// -------------------------------------------------------------------
// 全消去
// -------------------------------------------------------------------

TEST(CommandService, ClearCommands_AllCommandsRemoved)
{
    auto service = MakeCommandService();
    service->ClearCommands();

    EXPECT_EQ(service->GetCommand(SLUG_NAMEOF(TestCommandA)), nullptr);
    EXPECT_EQ(service->GetCommand(SLUG_NAMEOF(TestCommandB)), nullptr);
}

// -------------------------------------------------------------------
// コマンド名一覧
// -------------------------------------------------------------------

TEST(CommandService, GetRegisteredCommandNames_ContainsAutoRegistered)
{
    auto service = MakeCommandService();
    TVector<String> names;
    service->GetCommandNames(names);

    auto contains = [&](const char* name)
    {
        for (const auto& n : names)
            if (n == name) return true;
        return false;
    };

    EXPECT_TRUE(contains(SLUG_NAMEOF(TestCommandA)));
    EXPECT_TRUE(contains(SLUG_NAMEOF(TestCommandB)));
}

TEST(CommandService, GetRegisteredCommandNames_AfterManualRegister)
{
    auto service = MakeCommandService();
    service->RegisterCommand("TestCommandC", MakeReference<TestCommandC>());

    TVector<String> names;
    service->GetCommandNames(names);

    bool found = false;
    for (const auto& n : names)
        if (n == "TestCommandC") { found = true; break; }

    EXPECT_TRUE(found);
}

// -------------------------------------------------------------------
// ExecuteCommand（Vector<String> オーバーロード）
// -------------------------------------------------------------------

TEST(CommandService, ExecuteCommand_ValidArgs_ReturnsTrue)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    bool result = service->ExecuteCommand(provider, SLUG_NAMEOF(TestCommandA), MakeArgs({ "--input_file", "foo.txt" }));

    EXPECT_TRUE(result);
}

TEST(CommandService, ExecuteCommand_NoRequiredOption_ReturnsFalse)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    // input_file（必須）を渡さない
    bool result = service->ExecuteCommand(provider, SLUG_NAMEOF(TestCommandA), MakeArgs({ "--triangulate" }));

    EXPECT_FALSE(result);
}

TEST(CommandService, ExecuteCommand_UnknownCommand_ReturnsFalse)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    bool result = service->ExecuteCommand(provider, "unknown_command", MakeArgs({ "--input_file", "foo.txt" }));

    EXPECT_FALSE(result);
}

TEST(CommandService, ExecuteCommand_EmptyArgs_MissingRequired_ReturnsFalse)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    // TestCommandA は input_file が必須のため、引数なしでは失敗する
    bool result = service->ExecuteCommand(provider, SLUG_NAMEOF(TestCommandA), MakeArgs({}));

    EXPECT_FALSE(result);
}

TEST(CommandService, ExecuteCommand_EmptyArgs_NoRequiredOption_ReturnsTrue)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    // TestCommandB は必須オプションなし。引数なしでも実行できる
    bool result = service->ExecuteCommand(provider, SLUG_NAMEOF(TestCommandB), MakeArgs({}));

    EXPECT_TRUE(result);
}

TEST(CommandService, ExecuteCommand_NoRequiredOption_SucceedsForOptionalOnlyCommand)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    // TestCommandB は必須オプションなし
    bool result = service->ExecuteCommand(provider, SLUG_NAMEOF(TestCommandB), MakeArgs({ "--verbose" }));

    EXPECT_TRUE(result);
}

// -------------------------------------------------------------------
// ExecuteCommand（argc / argv オーバーロード）
// -------------------------------------------------------------------

TEST(CommandService, ExecuteCommand_ArgcArgv_ValidArgs_ReturnsTrue)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    const char* argv[] = { "--input_file", "foo.txt" };
    bool result = service->ExecuteCommand(provider, SLUG_NAMEOF(TestCommandA), 2, const_cast<char**>(argv));

    EXPECT_TRUE(result);
}

TEST(CommandService, ExecuteCommand_ArgcArgv_MissingRequired_ReturnsFalse)
{
    ServiceProvider provider;
    provider.AddSingleton<CommandService>();
    auto service = provider.GetService<CommandService>();

    const char* argv[] = { "--triangulate" };
    bool result = service->ExecuteCommand(provider, SLUG_NAMEOF(TestCommandA), 1, const_cast<char**>(argv));

    EXPECT_FALSE(result);
}
