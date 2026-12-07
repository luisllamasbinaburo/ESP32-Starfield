// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
using System.Globalization;

namespace StarfieldBridge;

public sealed class BridgeConfig
{
    public string Host { get; set; } = "localhost";
    public int Port { get; set; } = 1883;
    public string Username { get; set; } = "";
    public string Password { get; set; } = "";
    public string TopicRoot { get; set; } = "starfield/paper01";
    public string GameProcess { get; set; } = "Starfield";
    public string NextKey { get; set; } = "X";
    public string LowerKey { get; set; } = "C";
    public string RaiseKey { get; set; } = "V";
    public int KeyHoldMs { get; set; } = 35;
    public int KeyGapMs { get; set; } = 65;
    public int ReactorPower { get; set; } = 29;
    public int[] Capacities { get; set; } = [12, 12, 8, 12, 7, 10];

    public void Validate()
    {
        if (string.IsNullOrWhiteSpace(Host) || Port is < 1 or > 65535 ||
            string.IsNullOrWhiteSpace(TopicRoot) || TopicRoot.IndexOfAny(['#', '+', '\0']) >= 0 ||
            string.IsNullOrWhiteSpace(GameProcess) || Capacities is not { Length: 6 } ||
            Capacities.Any(n => n is < 0 or > 12) || ReactorPower is < 1 or > 72 ||
            KeyHoldMs is < 20 or > 80 || KeyGapMs is < 30 or > 100)
            throw new ArgumentException("Invalid bridge configuration. See bridge.example.json.");
        foreach (var key in new[] { NextKey, LowerKey, RaiseKey })
            if (key is not { Length: 1 } || key[0] is < 'A' or > 'Z')
                throw new ArgumentException("Keys must be single uppercase A-Z letters.");
        if (new[] { NextKey, LowerKey, RaiseKey }.Distinct().Count() != 3)
            throw new ArgumentException("Next, lower and raise keys must differ.");
    }
}

public sealed record PowerCommand(uint Id, int[] Values)
{
    public static bool TryParse(string payload, BridgeConfig config, out PowerCommand? command)
    {
        command = null;
        if (payload.Length > 96) return false;
        var parts = payload.Split(' ', StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length != 7 || !uint.TryParse(parts[0], NumberStyles.None, CultureInfo.InvariantCulture, out var id)) return false;
        int[] values = new int[6];
        for (int i = 0; i < values.Length; ++i)
            if (!int.TryParse(parts[i + 1], NumberStyles.None, CultureInfo.InvariantCulture, out values[i]) ||
                values[i] > config.Capacities[i]) return false;
        if (values.Sum() > config.ReactorPower) return false;
        command = new(id, values);
        return true;
    }

    public IEnumerable<char> Plan(BridgeConfig config)
    {
        // Start on LAS. Clear every rail, wrapping back to LAS before allocating.
        // Twelve taps also cross empty / disabled slots without assuming their capacity.
        for (int system = 0; system < 6; ++system)
        {
            for (int step = 0; step < 12; ++step) yield return config.LowerKey[0];
            yield return config.NextKey[0];
        }
        for (int system = 0; system < 6; ++system)
        {
            for (int step = 0; step < Values[system]; ++step) yield return config.RaiseKey[0];
            yield return config.NextKey[0];
        }
    }
}
