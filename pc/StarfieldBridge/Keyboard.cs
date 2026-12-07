// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;

namespace StarfieldBridge;

internal static class Keyboard
{
    // Include all INPUT union members: SendInput requires the native struct size.
    [StructLayout(LayoutKind.Sequential)] private struct Input { public uint Type; public InputData Data; }
    [StructLayout(LayoutKind.Explicit)] private struct InputData
    {
        [FieldOffset(0)] public MouseInput Mouse;
        [FieldOffset(0)] public KeyInput Key;
        [FieldOffset(0)] public HardwareInput Hardware;
    }
    [StructLayout(LayoutKind.Sequential)] private struct MouseInput
    { public int X, Y; public uint MouseData, Flags, Time; public UIntPtr ExtraInfo; }
    [StructLayout(LayoutKind.Sequential)] private struct KeyInput
    { public ushort VirtualKey, Scan; public uint Flags, Time; public UIntPtr ExtraInfo; }
    [StructLayout(LayoutKind.Sequential)] private struct HardwareInput
    { public uint Message; public ushort Low, High; }

    [DllImport("user32.dll", SetLastError = true)] private static extern uint SendInput(uint count, Input[] inputs, int size);
    [DllImport("user32.dll")] private static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr window, out uint processId);
    [DllImport("user32.dll")] private static extern uint MapVirtualKey(uint code, uint mapType);

    public static bool HasGameFocus(string name)
    {
        if (!OperatingSystem.IsWindows()) return false;
        GetWindowThreadProcessId(GetForegroundWindow(), out var id);
        try { return Process.GetProcessById((int)id).ProcessName.Equals(name, StringComparison.OrdinalIgnoreCase); }
        catch (ArgumentException) { return false; }
        catch (InvalidOperationException) { return false; }
    }

    private static void Send(char key, bool release)
    {
        Input input = new() { Type = 1, Data = new() { Key = new()
        { Scan = (ushort)MapVirtualKey(key, 0), Flags = 0x0008u | (release ? 0x0002u : 0) } } };
        if (SendInput(1, [input], Marshal.SizeOf<Input>()) != 1)
            throw new Win32Exception(Marshal.GetLastWin32Error(), "SendInput failed.");
    }

    public static async Task Tap(char key, BridgeConfig config, CancellationToken token)
    {
        if (!HasGameFocus(config.GameProcess)) throw new InvalidOperationException("Game lost focus. Recalibrate on LAS before restarting.");
        try { Send(key, false); await Task.Delay(config.KeyHoldMs, token); }
        finally { Send(key, true); }
        await Task.Delay(config.KeyGapMs, token);
    }
}
