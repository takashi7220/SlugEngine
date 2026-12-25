#include "core/window/WindowEventListner.hpp"
#include "core/debug/CompileMessage.hpp"

namespace slug::core
{

WindowEventListner::WindowEventListner()
{
    SLUG_COMPILE_TODO_MESSAGE("Not Thread Safe")
}

WindowCallbackID WindowEventListner::RegisterCallback(const RegisterParam& param)
{
    WindowCallbackID id = WindowCallbackID::Generate();
    CallbackMapPerEvent& callbackMapPerEvent = m_callbacks[param.targetWindow][param.type];
    if (callbackMapPerEvent.find(id) == callbackMapPerEvent.end())
    {
        callbackMapPerEvent[id] = param.callback;
    }
    return id;
}

void WindowEventListner::UnregisterCallback(WindowCallbackID id)
{
    for (auto& callbackMapPerWindow : m_callbacks)
    {
        for (auto& callbackMapPerEvent : callbackMapPerWindow.second)
        {
            if (callbackMapPerEvent.second.find(id) != callbackMapPerEvent.second.end())
            {
                callbackMapPerEvent.second.erase(id);
            }
        }
    }
}

bool WindowEventListner::HasCallback(WindowID windowID, WindowEventType type) const
{
    auto callbackMapPerWindow = m_callbacks.find(windowID);
    if (callbackMapPerWindow == m_callbacks.end())
    {
        return false;
    }

    auto callbackMapPerEvent = callbackMapPerWindow->second.find(type);
    if (callbackMapPerEvent == callbackMapPerWindow->second.end())
    {
        return false;
    }

    return !callbackMapPerEvent->second.empty();
}

void WindowEventListner::SendEvent(const core::WindowEventBase* event) const
{
    WindowID windowID = event->id;
    WindowEventType type = event->GetType();
    auto windowIt = m_callbacks.find(windowID);
    if (windowIt == m_callbacks.end())
    {
        return;
    }
    auto eventIt = windowIt->second.find(type);
    if (eventIt == windowIt->second.end())
    {
        return;
    }
    CallbackMapPerEvent callbacksCopy = eventIt->second;
    for (const auto& callback : callbacksCopy)
    {
        callback.second(event);
    }
}
}
