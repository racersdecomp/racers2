# The unreleased network layer

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

The retail game has no multiplayer-over-network option in its menus. The executable nevertheless
contains a complete peer-to-peer session layer on **DirectPlay 8**, and a **deterministic-lockstep
input exchange** wired into the controller code. A page object, apparently a developer test page,
drives it. This page documents what the code does. Whether any shipped menu can reach it is **not
established** (see [Open questions](#open-questions)).

Code: the network object `NetworkManager` (class `cNetworkManager`, both PS2 names; 0x654768, vtable 0x535be8, 0x230 bytes; methods 0x4b14e0 to
0x4b28e0, plus the packet, send and message code at 0x4f2fb0 to 0x4f4910). The controller code
reaches it through `gpNetworkManager` (0x549fbc). 24 of its 38 session-layer functions and its vtable are
byte-exact; the message handler and the input sender are complete but not byte-exact. No logic
differences are known.

## Session layer

- **Initialisation.**
  - Table limits (players, sessions, devices, providers, pool and queue sizes) come from a parameter
    block.
  - The layer creates `CLSID_DirectPlay8Peer` and `CLSID_DirectPlay8LobbiedApplication` (so lobby
    launch is supported) and initialises both with message callbacks.
  - It enumerates the service providers: TCP/IP, IPX, serial and modem are recognised.
  - The application GUID is `{69E5D608-7FA4-11D2-90DC-00409503B8D0}`.
- **Provider selection** creates the host and device address objects and calls `SetSP` on them.
  The per-provider parameters (port, baud rate, phone number, device index) are **validated but
  never applied** to the addresses. Sessions therefore always use DirectPlay's defaults.
- **Hosting.**
  - `Host()` uses the application GUID and the maximum player count.
  - A host starts "closed": while an open flag is clear, enumeration queries and connection attempts
    are refused with `E_FAIL`. The page sets the flag when the game is ready.
- **Joining.**
  - `EnumHosts` runs with an infinite count and timeout. Each response is stored in a session list
    under a spin lock, deduplicated by instance GUID.
  - Joining cancels the enumeration and calls an asynchronous `Connect`. Connection state:
    0 none, 1 joining, 2 connected or hosting.
- **Threading.** DirectPlay callbacks run on DirectPlay's threads. They queue most messages for the
  main thread, which drains the queue once per frame. Shared counters are `volatile` for that reason.

DirectPlay messages handled: connect complete, create player, destroy player, indicate connect,
enumeration query and response, host migration (only logged: "Asked to become the new host"),
receive, send complete, terminate session.

### Players

Each player slot (0x250 bytes) holds:

| offset | size | meaning |
|---|---|---|
| 0x000 | 4 | DirectPlay player id (DPNID) |
| 0x004 | 4 | **game** player id, assigned by the host |
| 0x008 | 0x20 | name |
| 0x028 | 4 | host flag |
| 0x044 | 4 | the controller record that receives this player's input |
| 0x048 | 64 × 4 | ring of input frame numbers received |
| 0x148 | 64 × 4 | ring of input frame numbers forwarded |
| 0x248, 0x24C | 4 + 4 | ring indices |

When a player joins, the host assigns it the next game id and sends it an id packet.

## Application packets

Every send goes through one function with option flags:

| flag | meaning |
|---|---|
| 0x01 | reliable |
| 0x02 | sequenced |
| 0x04 | check that the target is not blocked |
| 0x08 | broadcast |
| 0x10 | to the host only |
| 0x20 | synchronous |
| 0x40 | no loopback |

Buffers come from a packet pool and carry an 8-byte header (size, send id). On receipt, a payload
whose first int32 is negative is an internal packet. Otherwise it goes to the application's receive
callback with the sender's game id.

| type (int32) | size | layout | meaning |
|---|---|---|---|
| −1 | 12 | {type, DPNID, game id} | host to new player: id assignment |
| −10 | 12 | {type, DPNID, game id} | reply carrying the sender's own ids |
| −100 | 16 | {type, game id, controller state (4 bytes), frame} | one player's input for one frame |
| −1000 | 8 | {type, frame} | resend request for that frame |

## Lockstep input exchange

The controller code calls the network layer once per input frame for the local controller record:

1. **Local input.** The local state for frame *f* is sent as a −100 packet: a client sends to the
   host only; the host sends to everybody.
2. **Relay.** The host stores each client's input in that client's controller record. It relays each
   frame to all other players once (the forwarded ring deduplicates).
3. **Remote records.** A record that belongs to a remote player needs frame *f* before the
   simulation can use it. The "wait for frame" call stalls the game in a loop that services the
   network until the frame arrives.
4. **Resends.** After 90 ms without it, the game sends a −1000 resend request to that player. The
   player answers from its stored history if it still has the frame.
5. **Frame offset.** A controller frame offset pushes each player's frames forward [inferred: input
   delay to hide latency].

This exchanges inputs only, never game state. For it to work, every machine must simulate
identically from the same inputs. The fixed 30 Hz step driven by input frames
([boot-and-main-loop.md](boot-and-main-loop.md#timing-model)) fits that design. Whether random seeds
and other state are synchronised at session start has **not been checked**.

## Who calls it

- **Controller code.** It calls the input slots of the network object every frame. Several other
  units only ever call the "set networked game active" slot, with "off".
- **The test page.** One page object (around 0x493450-0x4953e0; vtable 0x5341ec) uses the host,
  leave, open, id and statistics calls. It contains the strings `"xxx's Game"` (patched with letters
  to make a session name), `"TESTNAME"` and `"Server thinks there are %d laps"`, and has eight player
  slots. It looks like a developer test page.
- **No other callers.** The enumeration and join side (list sessions, join) has no callers at all
  except through that page's function-pointer tables. Reviving network play would need a front end
  for hosting, listing and joining.

## Open questions

- Can any shipped menu construct the test page? No direct code reference to its entry points has
  been found. The object factory or vtable reference at 0x491a60 is the lead.
- Does network mode synchronise random seeds, and is the simulation fully deterministic (x87
  precision, timer reads, uninitialised data)?
