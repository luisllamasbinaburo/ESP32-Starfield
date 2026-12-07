// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
namespace StarfieldBridge;

internal static class SelfTest
{
    public static int Run()
    {
        try
        {
            var config = new BridgeConfig();
            config.Validate();
            string[] invalid = ["", "1 0 0", "-1 0 0 0 0 0 0", "1 13 0 0 0 0 0", "1 12 12 8 12 7 10",
                "1 -1 0 0 0 0 0", "1 0 0 0 0 0 0 extra", "4294967296 0 0 0 0 0 0", "1 0 0 0 0 0 99999999999"];
            foreach (var message in invalid)
                if (PowerCommand.TryParse(message, config, out _)) throw new Exception("Accepted: " + message);
            var random = new Random(42);
            for (int iteration = 0; iteration < 200; ++iteration)
            {
                int[] target = new int[6];
                int budget = config.ReactorPower;
                for (int i = 0; i < 6; ++i) { target[i] = random.Next(Math.Min(budget, config.Capacities[i]) + 1); budget -= target[i]; }
                if (!PowerCommand.TryParse($"{iteration} {string.Join(' ', target)}", config, out var command)) throw new Exception("Rejected valid target.");
                int[] actual = new int[6];
                int remaining = config.ReactorPower;
                for (int i = 0; i < 6; ++i) { actual[i] = random.Next(Math.Min(remaining, config.Capacities[i]) + 1); remaining -= actual[i]; }
                int selected = 0;
                foreach (char key in command!.Plan(config))
                {
                    if (key == config.NextKey[0]) selected = (selected + 1) % 6;
                    else if (key == config.LowerKey[0]) actual[selected] = Math.Max(0, actual[selected] - 1);
                    else if (key == config.RaiseKey[0] && actual.Sum() < config.ReactorPower)
                        actual[selected] = Math.Min(config.Capacities[selected], actual[selected] + 1);
                }
                if (selected != 0 || !actual.SequenceEqual(target)) throw new Exception("Macro failed to converge.");
            }
            Console.WriteLine("PASS: protocol rejection cases and 200 reset / allocation simulations. No keyboard input sent.");
            return 0;
        }
        catch (Exception ex) { Console.Error.WriteLine(ex.Message); return 1; }
    }
}
