// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
using System.Text;
using System.Text.Json;
using System.Threading.Channels;
using MQTTnet;
using MQTTnet.Client;
using MQTTnet.Protocol;
using StarfieldBridge;

if (args.Contains("--self-test")) return SelfTest.Run();
if (args.Contains("--help"))
{
    Console.WriteLine("StarfieldBridge [--config FILE] [--send-keys --calibrated] [--self-test]\nDefault: preview only. Live input requires Windows, game focus and LAS selected.");
    return 0;
}
using var shutdown = new CancellationTokenSource();
Console.CancelKeyPress += (_, e) => { e.Cancel = true; shutdown.Cancel(); };
var token = shutdown.Token;
try
{
    if (args.Any(arg => arg.StartsWith("--") && arg is not ("--config" or "--send-keys" or "--calibrated")))
        throw new ArgumentException("Unknown option. Use --help.");
    var configIndex = Array.IndexOf(args, "--config");
    if (configIndex >= 0 && configIndex + 1 >= args.Length) throw new ArgumentException("--config needs a path.");
    var configPath = configIndex >= 0 ? args[configIndex + 1] : "bridge.json";
    var config = JsonSerializer.Deserialize<BridgeConfig>(File.ReadAllText(configPath), new JsonSerializerOptions
    { PropertyNameCaseInsensitive = true }) ?? throw new ArgumentException("Empty configuration.");
    config.Validate();
    bool live = args.Contains("--send-keys");
    if (live && (!OperatingSystem.IsWindows() || !args.Contains("--calibrated")))
        throw new ArgumentException("Live input needs Windows and --calibrated (select LAS in flight first).");
    Console.WriteLine(live ? "LIVE INPUT: select LAS, keep Starfield in flight and in focus." : "PREVIEW MODE: no keyboard input will be sent.");
    using var mqtt = new MqttFactory().CreateMqttClient();
    var queue = Channel.CreateBounded<PowerCommand>(1);
    bool calibrated = true;
    int busy = 0;
    var history = new Dictionary<uint, string>();
    var order = new Queue<uint>();
    var sync = new object();

    async Task Status(uint id, string state)
    {
        lock (sync)
        {
            if (!history.ContainsKey(id)) order.Enqueue(id);
            history[id] = state;
            while (order.Count > 64) history.Remove(order.Dequeue());
        }
        if (mqtt.IsConnected)
            await mqtt.PublishAsync(new MqttApplicationMessageBuilder().WithTopic(config.TopicRoot + "/status")
                .WithPayload($"{id} {state}").WithQualityOfServiceLevel(MqttQualityOfServiceLevel.AtMostOnce)
                .WithRetainFlag(false).Build(), token);
        Console.WriteLine($"{id}: {state}");
    }

    mqtt.ApplicationMessageReceivedAsync += async e =>
    {
        // A retained request must never become keyboard input after a reconnect.
        if (e.ApplicationMessage.Retain || e.ApplicationMessage.Topic != config.TopicRoot + "/command") return;
        var payload = Encoding.UTF8.GetString(e.ApplicationMessage.PayloadSegment);
        if (!PowerCommand.TryParse(payload, config, out var command) || command is null)
        { Console.WriteLine("Rejected malformed / over-budget command."); return; }
        string? previous;
        lock (sync) history.TryGetValue(command.Id, out previous);
        if (previous is not null) { await Status(command.Id, previous); return; }
        if (Interlocked.CompareExchange(ref busy, 1, 0) != 0) { await Status(command.Id, "busy"); return; }
        lock (sync) { history[command.Id] = "working"; order.Enqueue(command.Id); }
        if (!queue.Writer.TryWrite(command)) { Interlocked.Exchange(ref busy, 0); await Status(command.Id, "busy"); }
    };

    async Task ProcessCommands()
    {
        await foreach (var command in queue.Reader.ReadAllAsync(token))
        {
            try
            {
                if (!mqtt.IsConnected || (live && !calibrated)) throw new InvalidOperationException("Reconnect / recalibration required.");
                await Status(command.Id, "working");
                var plan = command.Plan(config).ToArray();
                Console.WriteLine($"Target [{string.Join(", ", command.Values)}], {plan.Length} taps.");
                foreach (char key in plan)
                {
                    token.ThrowIfCancellationRequested();
                    if (!mqtt.IsConnected) throw new InvalidOperationException("Broker disconnected during command.");
                    if (live) await Keyboard.Tap(key, config, token);
                }
                await Status(command.Id, live ? "sent" : "preview");
            }
            catch (Exception ex) when (ex is not OperationCanceledException)
            {
                if (live) calibrated = false;
                Console.WriteLine(ex.Message);
                try { await Status(command.Id, "error"); } catch (Exception) when (!token.IsCancellationRequested) { }
            }
            finally { Interlocked.Exchange(ref busy, 0); }
        }
    }

    var worker = ProcessCommands();
    try
    {
        while (!token.IsCancellationRequested)
        {
            if (!mqtt.IsConnected)
            {
                try
                {
                    var options = new MqttClientOptionsBuilder().WithTcpServer(config.Host, config.Port)
                        .WithClientId("starfield-bridge-" + Guid.NewGuid().ToString("N"))
                        .WithCleanSession().WithTimeout(TimeSpan.FromSeconds(5));
                    if (config.Username.Length > 0) options.WithCredentials(config.Username, config.Password);
                    await mqtt.ConnectAsync(options.Build(), token);
                    var subscription = await mqtt.SubscribeAsync(new MqttClientSubscribeOptionsBuilder()
                        .WithTopicFilter(config.TopicRoot + "/command", MqttQualityOfServiceLevel.AtMostOnce).Build(), token);
                    if (subscription.Items.Any(item => (int)item.ResultCode >= 128))
                        throw new InvalidOperationException("Broker rejected the command subscription. Check its ACL.");
                    Console.WriteLine("MQTT connected. Waiting for profile requests.");
                }
                catch (Exception ex) when (ex is not OperationCanceledException)
                {
                    Console.WriteLine("MQTT retry: " + ex.Message);
                    if (mqtt.IsConnected)
                        await mqtt.DisconnectAsync(new MqttClientDisconnectOptionsBuilder().Build(), token);
                    await Task.Delay(5000, token);
                }
            }
            await Task.Delay(250, token);
        }
    }
    finally
    {
        shutdown.Cancel();
        queue.Writer.TryComplete();
        try { await worker; } catch (OperationCanceledException) { }
    }
}
catch (OperationCanceledException) { return 0; }
catch (Exception ex) { Console.Error.WriteLine(ex.Message); return 1; }
return 0;
