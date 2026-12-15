package org.openbw.androidtest;

/** Uses the real room protocol and a simulated clock to hold only selected peers' inputs. */
public final class RoomWaitingDetailsTest {
  public static void main(String[] args) throws Exception {
    RoomDrop105Test.Net net=new RoomDrop105Test.Net(4,null,null);
    net.start();
    net.hold[1]=true;
    net.hold[3]=true;
    RoomMatch host=net.games[0];
    RoomMatch guest=net.games[2];
    net.until(()->host.dropSeconds105()>=0 && guest.status.startsWith("Waiting for"),"waiting for held peers");
    int first=host.slotOf(1)<host.slotOf(3)?1:3;
    int second=first==1?3:1;
    String firstName="Peer "+first+" (P"+(host.slotOf(first)+1)+")";
    String secondName="Peer "+second+" (P"+(host.slotOf(second)+1)+")";
    String both="Waiting for "+firstName+", "+secondName;
    if(!host.diagnostics().contains(both) || !guest.diagnostics().contains(both))
      throw new AssertionError("Wrong missing slots on host or guest: "+host.diagnostics()+guest.diagnostics());
    if(!host.status.contains(firstName+" +1") || !host.status.contains("drop in"))
      throw new AssertionError("Countdown lost player identity: "+host.status);
    if(!host.diagnostics().matches("(?s).*Peer 2 — In game, ping [0-9]+ ms.*"))
      throw new AssertionError("Missing individual RTT");
    net.recover(1);
    net.until(()->host.status.startsWith("Waiting for Peer 3 (P"+(host.slotOf(3)+1)+")") && !host.status.contains("+1"),"remaining missing peer");
    net.recover(3);
    net.run(32);
    if(host.diagnostics().contains("Waiting for Peer"))throw new AssertionError("Stale waiting list");
    System.out.println("PASS named waits for host, relay client, multiple missing inputs, recovery and peer RTT");
  }
}
