# Internet rooms

In **Multiplayer → Select Connection**, choose **Internet → Network setup**. Enter the reachable address of a friend's host or a StarDroid directory seed. For several seeds, separate the addresses with commas. The default directory/host port is UDP 49387. Use `hostname:port` or `[IPv6]:port` to choose another port. The relay fields are optional.

- **Direct host.** Your friend selects Internet, hosts a map, and leaves the room open. If the hosting network allows incoming UDP 49387, enter the host's reachable IP address or DNS name in Network setup and choose Join Game.
- **Shared directory.** Both players enter a reachable seed. Host Game advertises the map and available seats. Join Game lists rooms and prompts for the password when needed. A full human roster can still show **Observers only** if the host has an open observer place. Two reachable seeds can exchange rooms. A seed that shares advertisements only sees public room metadata and signed join introductions.
- **Restrictive networks.** Starting from the same directory does not guarantee a direct game connection. The signed introductions carry local and observed UDP endpoints from the game socket. When direct connectivity fails, Internet rooms can use a connected match participant or a configured game relay. See [running a relay](internet-relay204.md).

An operator can start a seed with JDK 17 and the release source. Run from the project root:

```sh
mkdir -p build/directory204
javac --release 8 -d build/directory204 \
  app/src/main/java/org/openbw/androidtest/RoomProtocol.java \
  app/src/main/java/org/openbw/androidtest/Directory204.java \
  tools/room-directory204/DirectorySeed204.java
java -cp build/directory204 org.openbw.androidtest.DirectorySeed204 seed.key 49387
```

Allow inbound UDP to the chosen port on the host and its router. Give that address to players. For a second seed, add the first seed's address after the port, for example `first.example.org:49387`. Keep the generated private key with that installation.

A seed first verifies that a neighbor can receive a signed challenge at its address. Room records carry a host signature, a game protocol version, a room session, a sequence and a short expiry. Neighbors propagate validated updates, withdrawals and targeted join introductions. Hosts that stop responding age out of the directory within 45 seconds, allowing for clock differences. Game connections authenticate the identity from the selected record.

The address list is empty on a fresh installation. StarDroid Internet rooms use their own protocol. The SC4J BeaconLink network, Battle.net and the Remastered PC LAN mode keep their own directories.
