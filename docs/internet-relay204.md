# Operating a StarDroid game relay

Players who can reach one another use their direct UDP connection. If direct checks fail, a reachable third player in the same match can help. Two players behind restrictive NATs can use an operator-run game relay.

On a Linux host with a JDK, run these commands from the StarDroid source root.

```sh
mkdir -p build/relay204
javac -d build/relay204 app/src/main/java/org/openbw/androidtest/GameRelay204.java tools/internet204/GameRelayServer204.java
java -cp build/relay204 org.openbw.androidtest.GameRelayServer204 init relay-private.properties
java -cp build/relay204 org.openbw.androidtest.GameRelayServer204 serve relay-private.properties 0.0.0.0 34789
```

Allow inbound UDP on the chosen port. Give authorized players the server address, port and client credential printed by `init`. Set those values in Internet connection settings on both devices. Players also need a common reachable discovery seed. The relay and the seed can run on the same machine using different ports.

The operator file contains the relay's private signing key and access key. Protect it with filesystem permissions. To revoke the distributed credential, stop the process, initialize a new file, restart, and distribute the replacement credential. Restarting clears active allocations.

The server checks a return-path cookie, an access proof, the client's signature and the reciprocal room permission before forwarding game data. Each direction has a separate short-lived allocation and authenticated packet counter. The relay sends gameplay only to an enrolled endpoint with a matching reverse allocation. End-to-end game encryption remains active through the relay.

Idle allocations expire after 75 seconds. One instance permits 96 allocations with at most 24 per source IP. Each sending allocation has a 160 KiB/s budget and the instance has a combined 1.5 MiB/s forwarding budget. Participant helpers use the same limits and accept exclusively their current match host and its introduced peers. Actual capacity depends on the operator connection.

This is a StarDroid room relay. Its wire format is specific to StarDroid. It requires a reachable operator endpoint and a shared credential. No public relay address or operator credential is bundled with the app.
