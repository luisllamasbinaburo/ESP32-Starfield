# MQTT protocol

Default root: `starfield/paper01`. Use a separate root per panel/bridge pair.

| Topic | Direction | Payload |
|---|---|---|
| `starfield/paper01/command` | Panel to bridge | `<id> <LAS> <BAL> <MIS> <ENG> <SHD> <GRV>` |
| `starfield/paper01/status` | Bridge to panel | `<id> <state>` |

IDs are unsigned 32-bit decimal integers. The panel starts from a random session value and increments it for each request. Values are unsigned decimal integers, constrained by the configured capacities and reactor budget. Exactly six values are required. Malformed commands are logged and dropped without keyboard input.

Example command: `123456 0 0 0 12 7 10`.

States: `working`, `sent`, `preview`, `error`, `busy`. `sent` confirms only completion of the keyboard macro. `preview` means no keyboard input was attempted. The panel accepts status only for its currently pending ID and times out after 30 seconds. Errors and timeouts do not trigger retries.

Both directions use QoS 0 and retain=false. A dropped command or status can cause a timeout; there is no automatic delivery guarantee or retry. The bridge ignores any incoming command marked retained. A clean MQTT session avoids queued offline commands. The last 64 IDs are cached in memory to prevent repeated execution during one bridge run. Restarting the bridge clears that cache.

The panel subscribes after connecting. Network reconnection does not send its current profile. Only an explicit profile selection or center-button click can submit a request. Manual rail edits and the automatic demo do not submit commands.

The firmware uses plain TCP and optional broker credentials on a trusted LAN. Configure broker ACLs so only the intended panel publishes commands and only its bridge publishes status. This protocol is deliberately incompatible with the original `starfield/get` page-number experiment.
