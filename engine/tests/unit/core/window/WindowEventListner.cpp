#include <gtest/gtest.h>
#include "core/window/WindowEventListner.hpp"

using namespace slug::core;

namespace
{

TEST(WindowEventListner, UnregisterCallbackDuringSendEvent)
{
    WindowEventListner listener;
    WindowID windowID = WindowID::Generate();

    WindowCallbackID registeredID = {};
    bool called = false;

    registeredID = listener.RegisterCallback({ .targetWindow = windowID,
        .type = WindowEventType::WindowClose,
        .callback = [&](const WindowEventBase*)
    {
        called = true;
        listener.UnregisterCallback(registeredID);
    } });

    WindowCloseEvent event(windowID);
    listener.SendEvent(&event);

    EXPECT_TRUE(called);
    EXPECT_FALSE(listener.HasCallback(windowID, WindowEventType::WindowClose));
}

TEST(WindowEventListner, RegisterCallbackDuringSendEventDoesNotFireInSameCall)
{
    WindowEventListner listener;
    WindowID windowID = WindowID::Generate();

    int callCount = 0;

    listener.RegisterCallback({ .targetWindow = windowID,
        .type = WindowEventType::WindowClose,
        .callback = [&](const WindowEventBase*)
    {
        ++callCount;
        listener.RegisterCallback({ .targetWindow = windowID,
            .type = WindowEventType::WindowClose,
            .callback = [&](const WindowEventBase*)
        {
            ++callCount;
        } });
    } });

    WindowCloseEvent event(windowID);
    listener.SendEvent(&event);

    EXPECT_EQ(callCount, 1);

    listener.SendEvent(&event);

    EXPECT_EQ(callCount, 3);
}

}
