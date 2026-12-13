# Steam tunnel

`SteamTunnel.exe` lets players connect without opening or forwarding a port. It carries the game's UDP traffic over the Steam relay network (Steam Datagram Relay). Client and server are unchanged: they still talk plain UDP to `127.0.0.1`.

## Use
Both PCs need Steam running and an account that owns the game. The tunnel finds the game through the registry, or takes the folder with `--game`.

**Host**
1. Start the server as usual (port 10578).
2. Run `SteamTunnel host`. It prints your Steam ID; send it to the other players.

**Joining player**
1. Run `SteamTunnel join <host Steam ID>`.
2. In the game, connect to `127.0.0.1:10578` with the server password.

`--port` changes the server port on the host and the local port on the joining PC. One tunnel on the host serves any number of players.

## How it works
- Uses `ISteamNetworkingMessages` from the game's own `steam_api64.dll`, loaded at runtime. There is no build dependency on the Steamworks SDK.
- Runs under the game's app ID (Fallout 4 377160, Skyrim Special Edition 489830), so Steam shows the player as in game while it runs.
- Every datagram carries a 2 byte tag: the UDP port of the game client on the joining PC. The host opens one local socket per Steam ID and tag, so the server sees every game session as its own address, even after a crash left an old session behind.
- The host accepts every session and relies on the server password. A joining PC only accepts its host.
- Relay only: ICE (direct connections) is off because `steamwebrtc64.dll` crashed in testing. Relay latency in a test between two PCs in Germany: about 2 s to connect, a median of 30 to 33 ms.

## Open questions
- Whether Valve is fine with a mod using the game's app ID for relay traffic.
- Integration into the launcher and the UI, so players do not need a second window.
