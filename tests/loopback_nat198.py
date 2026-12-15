"""Real loopback UDP mappings for StarDroid's future internet transport tests."""
import contextlib
import ipaddress
import socket
import unittest


def endpoint(ip="127.0.0.1"):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((ip, 0))
    sock.settimeout(.08)
    return sock


class Nat:
    def __init__(self, kind):
        self.kind = kind
        self.mappings = {}
        self.inside = set()

    def send(self, sender, dest, data, now):
        if not ipaddress.ip_address(dest[0]).is_loopback:
            raise ValueError("NAT fixtures require loopback endpoints")
        if dest in self.inside:
            sender.sendto(data, dest)
            return sender.getsockname()
        key = (sender.getsockname(), dest if self.kind == "symmetric" else None)
        if key not in self.mappings:
            self.mappings[key] = (endpoint(), set(), now)
        sock, allowed, _ = self.mappings[key]
        allowed.add(dest)
        self.mappings[key] = sock, allowed, now
        sock.sendto(data, dest)
        return sock.getsockname()

    def deliver(self, key):
        sock, allowed, _ = self.mappings[key]
        data, remote = sock.recvfrom(64)
        if (self.kind == "cone" or remote in allowed or
                self.kind == "address-restricted" and any(a[0] == remote[0] for a in allowed)):
            sock.sendto(data, key[0])
            return True
        return False

    def expire(self, now):
        for key, (sock, _, seen) in list(self.mappings.items()):
            if now - seen >= 30000:
                sock.close()
                del self.mappings[key]

    def close(self):
        self.expire(2**63)


class NatTests(unittest.TestCase):
    def test_mappings_filters_expiry_and_local_shortcut(self):
        for kind in ("cone", "address-restricted", "port-restricted", "symmetric"):
            with self.subTest(kind=kind), contextlib.ExitStack() as stack:
                inside, local, peer, port, other = [stack.enter_context(endpoint(ip)) for ip in
                    ("127.0.0.1", "127.0.0.1", "127.0.0.2", "127.0.0.2", "127.0.0.3")]
                nat = Nat(kind)
                stack.callback(nat.close)
                nat.inside.update((inside.getsockname(), local.getsockname()))
                mapped = nat.send(inside, peer.getsockname(), b"game-query", 0)
                self.assertEqual(peer.recvfrom(64), (b"game-query", mapped))
                key = next(iter(nat.mappings))
                for sender, accepted in ((peer, True), (port, kind in ("cone", "address-restricted")),
                                         (other, kind == "cone")):
                    sender.sendto(b"room-reply", mapped)
                    self.assertEqual(nat.deliver(key), accepted)
                    if accepted:
                        self.assertEqual(inside.recvfrom(64)[0], b"room-reply")
                    else:
                        with self.assertRaises(socket.timeout): inside.recvfrom(64)
                second = nat.send(inside, port.getsockname(), b"two", 5)
                self.assertEqual(port.recvfrom(64), (b"two", second))
                self.assertEqual(mapped == second, kind != "symmetric")
                before = len(nat.mappings)
                nat.send(inside, local.getsockname(), b"local", 100)
                self.assertEqual(local.recvfrom(64), (b"local", inside.getsockname()))
                self.assertEqual(len(nat.mappings), before)
                nat.expire(29999)
                self.assertIn(key, nat.mappings)
                nat.expire(30005)
                self.assertFalse(nat.mappings)
                mapped2 = nat.send(inside, peer.getsockname(), b"fresh", 31000)
                self.assertEqual(peer.recvfrom(64), (b"fresh", mapped2))


if __name__ == "__main__":
    unittest.main()
