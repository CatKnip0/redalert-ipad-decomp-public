# How two devices play together

Read from `src/net` and from the functions of `matching/net` that match byte for byte. Two players, over Wi-Fi (TCP, found by UDP
beacons) or Bluetooth (GameKit). No server on the internet was found.

**There is no lockstep.** No turn number, no checksum and no comparison of the two games was found. Each device runs its own game and applies
the other's messages when they arrive.

- **Sent:** events, such as orders, paths, new units, placing, production, selling, garrisons, captures, super weapons and damage. They
  are collected and sent once per frame, from a buffer of 0x400 bytes that goes out early when it would overflow.
- **The host decides damage.** The other device ignores its own hits and applies only the ones the host sends.
- **The host corrects the other side** about every 1,000 ms for each unit and building (read in the disassembly of `CUnit::Update` and
  `CBuilding::Update`). Units: status, order, target, hit points and position; the position is not applied while the unit is moving.
  Buildings: hit points and status, except when the receiver's building already has status 5.
- **Late or lost:** the game never sends anything again; it relies on TCP, or on GameKit's reliable mode. A ping is queued every
  2,000 ms. After 10,000 ms without one during play the game shows message 0x309 and disconnects. Only pings (and pause and resume) reset that
  timer. A failed receive or a short send ends the connection.
- **Round trip:** measured all the time, each value capped at 2,000 ms, averaged over about 30. What uses it was not found.
- **Map and factions:** the client takes over the host's level number (`SetParam(3, level)`; `src/` loses that argument).

Slips of the original, seen in matching functions:

- The message for a downloaded map allocates 5 bytes, sends 8 and never frees them.
- When the host changes faction, the client's list is set with the old faction before the new one is stored.
- An unknown message is passed on with a pointer to the wrong byte. Harmless.
- Not in a matching function: `GameClient::ParseBeacon` ends the host's name one byte too late.
