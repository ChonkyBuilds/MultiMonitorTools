#include "MMTKeyboardHook.hpp"
#include "MMTVirtualDesktop.hpp"
#include "MMTHotkeys.hpp"

#include <qDebug>
#include <QThread>

#include <thread>
#include <atomic>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace MMT {

namespace
{

bool keysDown[256];
DWORD previousKeyDownVk = 256;
DWORD previousKeyDownTime = 0;

//GetAsyncKeyState gets the state before the current key event. In case the current key is being queried we use the current key event as the result.
bool isKeyDown(DWORD vk, DWORD currentVk, bool currentDown)
{
    return (vk == currentVk) ? currentDown : ((GetAsyncKeyState(vk) & 0x8000) != 0);
}

Modifier getCurrentModifiers(DWORD currentVk, bool currentKeydown)
{
    Modifier modifier = Modifier::None;
    if (isKeyDown(VK_LCONTROL, currentVk, currentKeydown) || isKeyDown(VK_RCONTROL, currentVk, currentKeydown))
        modifier = modifier | Modifier::Control;
    if (isKeyDown(VK_LWIN, currentVk, currentKeydown) || isKeyDown(VK_RWIN, currentVk, currentKeydown))
        modifier = modifier | Modifier::Windows;
    if (isKeyDown(VK_LMENU, currentVk, currentKeydown) || isKeyDown(VK_RMENU, currentVk, currentKeydown))
        modifier = modifier | Modifier::Alt;
    if (isKeyDown(VK_LSHIFT, currentVk, currentKeydown) || isKeyDown(VK_RSHIFT, currentVk, currentKeydown))
        modifier = modifier | Modifier::Shift;
    return modifier;
}

LRESULT keyboardHook(const int code, const WPARAM wParam, const LPARAM lParam)
{
    if (code < 0)
    {
        return CallNextHookEx(0, code, wParam, lParam);
    }

    if (wParam == WM_KEYDOWN || wParam == WM_KEYUP || wParam == WM_SYSKEYDOWN || wParam == WM_SYSKEYUP)
    {
        bool keyDown = false;
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)
        {
            keyDown = true;
        }

        KBDLLHOOKSTRUCT* kbdStruct = (KBDLLHOOKSTRUCT*)lParam;
        DWORD keyCode = kbdStruct->vkCode;

        if (keyCode < 0 || keyCode > 255)
        {
            return CallNextHookEx(0, code, wParam, lParam);
        }

        //if a key triggers in succession but not from auto-repeat, the up-stroke might have been missed. Either way, should set it as false
        if (!(keyDown && keyCode == previousKeyDownVk && kbdStruct->time - previousKeyDownTime < 2000))
        {
            keysDown[keyCode] = false;
        }

        if (keyDown)
        {
            previousKeyDownVk = keyCode;
            previousKeyDownTime = kbdStruct->time;
        }

        auto currentModifiers = getCurrentModifiers(keyCode, keyDown);

        Hotkey noTriggerHotkey;
        noTriggerHotkey.modifier = currentModifiers;
        noTriggerHotkey.triggerKey = 0;

        if (HotkeyManager::instance()->findHotkey(noTriggerHotkey))
        {
            emit KeyboardHook::instance() -> hotkeyTriggered(noTriggerHotkey);
        }

        if (keyDown)
        {
            Hotkey currentHotkey;
            currentHotkey.modifier = currentModifiers;
            currentHotkey.triggerKey = keyCode;

            if (HotkeyManager::instance()->findHotkey(currentHotkey))
            {
                if (currentHotkey.rapidFire || !keysDown[keyCode])
                {
                    emit KeyboardHook::instance() -> hotkeyTriggered(currentHotkey);
                }
                keysDown[keyCode] = keyDown;

                if (!currentHotkey.callNextHook)
                {
                    return 1;
                }
            }
        }

        keysDown[keyCode] = keyDown;
    }

    return CallNextHookEx(0, code, wParam, lParam);
}

} // namespace

class KeyboardHookImpl : public KeyboardHook
{
public:
    KeyboardHookImpl()
    {

    }

    ~KeyboardHookImpl()
    {
        exit();
    }

    void run()
    {
        for (int i = 0; i < 256; i++)
        {
            keysDown[i] = (GetAsyncKeyState(i) & 0x8000) != 0;
        }

        auto hook = SetWindowsHookEx(WH_KEYBOARD_LL, (HOOKPROC)keyboardHook, NULL, 0);
        if (hook == NULL) 
        {
            qDebug() << "Keyboard hook failed!";
            _isRunning = false;
            return;
        }
        qDebug() << "keyboard hooked!";

        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0) > 0)
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        UnhookWindowsHookEx(hook);
        _isRunning = false;
    }

    void exit() override
    {
        auto threadId = GetThreadId(_thread.native_handle());
        if (threadId == 0)
        {
            return;
        }

        PostThreadMessage(threadId, WM_QUIT, 0, 0);

        if (_thread.joinable())
        {
            _thread.join();
        }
    }

    void initiate() override
    {
        if (_isRunning)
        {
            return;
        }

        if (_thread.joinable())
        {
            _thread.join();
        }

        _isRunning = true;
        _thread = std::thread(&KeyboardHookImpl::run, this);
    }

private:
    std::thread _thread;
    std::atomic<bool> _isRunning = false;
};

KeyboardHook* KeyboardHook::instance()
{
    static KeyboardHookImpl instance; return &instance;
}

}


