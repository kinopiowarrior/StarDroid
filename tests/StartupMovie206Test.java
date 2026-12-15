package org.openbw.androidtest;

import java.io.File;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/** The codec gate can hold a real Hd2Movie worker across the title readiness boundary. */
final class StartupMovie206Test {
  private static CountDownLatch entered, release;

  static void decodeFrame() {
    entered.countDown();
    try {
      if (!release.await(5, TimeUnit.SECONDS)) throw new AssertionError("Worker timed out");
    } catch (InterruptedException e) {
      throw new AssertionError(e);
    }
  }

  private static void require(boolean result, String message) {
    if (!result) throw new AssertionError(message);
  }

  public static void main(String[] args) throws Exception {
    for (boolean classic : new boolean[]{false, true}) {
      for (boolean beforeReady : new boolean[]{false, true}) {
        entered = new CountDownLatch(1);
        release = new CountDownLatch(1);
        LaunchTiming205 trace = new LaunchTiming205(Runnable::run, System::nanoTime, ignored -> {});
        try (Hd2Movie movie = new Hd2Movie(new File(args[0]), 16, 16, classic)) {
          try (LaunchTiming205.Binding ignored = trace.bind()) {
            movie.prepareFrame(0, true);
            movie.prepareFrame(0, true);
          }
          require(entered.await(5, TimeUnit.SECONDS), "Worker did not enter");
          String midway = trace.report();
          require(midway.contains(classic ? "Classic menu WebM workers" : "HD menu WebM workers"), midway);
          require(midway.contains("First-frame requests  1"), midway);
          require(midway.contains("Worker queue wait") && midway.contains("Acquire and open decoder")
              && midway.contains("Allocate first-frame bitmaps"), midway);
          require(!midway.contains("Decode first requested frame"), midway);
          require(midway.contains("First frames ready before Tap to continue  0"), midway);
          if (!beforeReady) trace.finish();
          String cutoff = trace.report();
          release.countDown();
          long timeout = System.nanoTime() + TimeUnit.SECONDS.toNanos(5);
          while (!movie.hasFrame() || (beforeReady && !trace.report().contains("Attempts finished before Tap to continue  1"))) {
            if (System.nanoTime() >= timeout) throw new AssertionError("Worker did not finish");
            Thread.sleep(2);
          }
          if (beforeReady) {
            trace.finish();
            String completed = trace.report();
            require(completed.contains("First frames ready before Tap to continue  1")
                && completed.contains("Decode first requested frame"), completed);
          } else {
            require(cutoff.equals(trace.report()), "Worker ending after readiness changed the report");
          }
        }
      }
    }
    System.out.println("PASS first WebM queue, decoder, allocation, frame, duplicate and readiness cutoff in Classic and HD");
  }
}
