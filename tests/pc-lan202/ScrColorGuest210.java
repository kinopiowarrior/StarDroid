package org.openbw.androidtest;

import java.io.File;
import java.net.InetAddress;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/** Drives the production guest as the local player would in the lobby. */
public final class ScrColorGuest210 implements ScrLanClient200.Listener {
    private final CountDownLatch done = new CountDownLatch(1);
    private ScrLanClient200 guest;
    private boolean requested, hostOverride;
    private volatile boolean confirmed;
    private volatile String reason = "";

    public void status(String text) {}
    public void ended(String why) { reason=why; done.countDown(); }
    public byte[] localTurn(int frame) { throw new AssertionError("Unexpected game start"); }

    public void lobby202(ScrLanPeer200.LobbyView view) {
        if (view.localSlot < 0 || view.countdownSeconds >= 0) return;
        int slot = view.localSlot;
        if (slot != 1 || view.localPeer != 1) throw new AssertionError("Wrong local player slot");
        if (hostOverride && view.seats[slot].color == 19) {
            confirmed = true;
            guest.close();
        } else if (requested && !hostOverride && view.seats[slot].color == 5) {
            hostOverride = true;
            guest.chooseColor(slot,19);
        } else if (!requested && view.colorAvailable(slot,19)) {
            if (view.seats[slot].color == 19 || view.seats[slot].color == 5) throw new AssertionError("Color already applied");
            requested = true;
            System.out.println("Guest chose color 19 for physical slot 1");
            guest.chooseColor(slot,19);
        }
    }

    public static void main(String[] args) throws Exception {
        ScrColorGuest210 test = new ScrColorGuest210();
        test.guest = new ScrLanClient200(InetAddress.getByName("127.0.0.1"), Integer.parseInt(args[0]),
            "ColorTest", new File(args[1]), test);
        try {
            test.guest.start();
            if (!test.done.await(17,TimeUnit.SECONDS) || !test.confirmed)
                throw new AssertionError("Guest failed to observe host decision: " + test.reason);
            System.out.println("PASS production guest applied the host override, requested again and displayed color 19");
        } finally { test.guest.close(); }
    }
}
