package org.openbw.androidtest;

import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;

public final class LaunchTiming206Test {
  private static int checks;

  private static void check(boolean condition, String message) {
    if (!condition) throw new AssertionError(message);
    ++checks;
  }

  public static void main(String[] args) throws Exception {
    AtomicLong nanos = new AtomicLong(1_000_000);
    List<Runnable> output = new ArrayList<>();
    List<String> lines = new ArrayList<>();
    LaunchTiming205 first = new LaunchTiming205(output::add, nanos::get, lines::add);
    LaunchTiming205 second = new LaunchTiming205(output::add, nanos::get, lines::add);
    check(LaunchTiming205.current() == null, "starts unbound");
    check(LaunchTiming205.begin("unused", "outside") == 0, "inactive timer skips clock");
    check(first.report().contains("in progress"), "partial report identified");

    try (LaunchTiming205.Binding startup = first.bind()) {
      nanos.addAndGet(9_000_000);
      first.mark("Title drawn");
      long sample = LaunchTiming205.begin("Menu", "Read layout");
      nanos.addAndGet(2_500_000);
      LaunchTiming205.end("Menu", "Read layout", sample);
      try (LaunchTiming205.Span layout = LaunchTiming205.span("Menu", "Read layout")) {
        nanos.addAndGet(750_000);
      }
      LaunchTiming205.note("Menu", "Optional art absent");
      LaunchTiming205.note("Menu", "Optional art absent");
      LaunchTiming205.count("Menu", "Files opened", 3);
      LaunchTiming205.count("Menu", "Files opened", 2);

      AtomicReference<Throwable> error = new AtomicReference<>();
      Thread renderer = new Thread(() -> {
        try {
          if (LaunchTiming205.current() != null) throw new AssertionError("worker inherited binding");
          LaunchTiming205.note("unused", "unbound renderer");
          try (LaunchTiming205.Binding renderStartup = first.bind()) {
            LaunchTiming205.count("Menu", "Files opened", 1);
            try (LaunchTiming205.Binding replacement = second.bind()) {
              LaunchTiming205.note("Other session", "Second only");
            }
            if (LaunchTiming205.current() != first) throw new AssertionError("binding not restored");
          }
          if (LaunchTiming205.current() != null) throw new AssertionError("worker retained binding");
        } catch (Throwable failure) {
          error.set(failure);
        }
      });
      renderer.start();
      renderer.join();
      check(error.get() == null, String.valueOf(error.get()));
      check(LaunchTiming205.current() == first, "worker binding isolated");
      String partial = first.report();
      check(partial.contains("Title drawn  9 ms"), "elapsed milestone");
      check(partial.contains("Read layout  3.25 ms (2 calls, longest 2.50 ms)"), "aggregate wall time");
      check(partial.contains("Files opened  6"), "worker counts included");
      check(partial.indexOf("Optional art absent") == partial.lastIndexOf("Optional art absent")
          && partial.contains("Optional art absent"), "deduplicate notes");
      check(!partial.contains("Second only") && !partial.contains("unbound renderer")
          && second.report().contains("Second only"), "no cross-run reporting");

      // Android caps one log record. A full installed pack can produce many rows.
      for (int i = 0; i < 90; ++i)
        LaunchTiming205.note("Large report", "A stable representative startup diagnostic row number " + i);
      LaunchTiming205.Span racing = LaunchTiming205.span("Late", "completion after ready");
      nanos.addAndGet(1_000_000);
      first.finish();
      check(LaunchTiming205.current() == null, "ready trace becomes inactive");
      check(output.size() == 1 && lines.isEmpty(), "format and log off ready callback");
      first.finish();
      check(output.size() == 1, "ready emitted once");
      String frozen = first.report();
      racing.close();
      first.mark("Late mark");
      first.since("Late", "worker callback", sample);
      LaunchTiming205.note("Late", "post-ready entry");
      check(frozen.equals(first.report()), "ignore late work after ready");
      check(!frozen.contains("in progress") && frozen.contains("Tap to continue ready  13 ms"),
          "finished milestone");
      output.get(0).run();
      check(frozen.length() > 4096, "test exceeds single Android log entry");
      List<String> expected = new ArrayList<>();
      for (String line : frozen.split("\n")) if (!line.isEmpty()) expected.add(line);
      check(lines.equals(expected), "all report rows logged individually intact, in order");
    }
    check(LaunchTiming205.current() == null, "unbind after finish");
    System.out.println("PASS " + checks + " launch timing and isolation checks");
  }
}
