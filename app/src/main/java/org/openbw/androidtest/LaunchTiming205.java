package org.openbw.androidtest;

import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.Map;
import java.util.concurrent.Executor;
import java.util.function.Consumer;
import java.util.function.LongSupplier;

/** One launch, shared by its UI, I/O and render threads only while they are doing startup work. */
final class LaunchTiming205 {
  private static final ThreadLocal<LaunchTiming205> THREAD = new ThreadLocal<>();
  private final long started;
  private final LongSupplier clock;
  private final Consumer<String> log;
  private final Executor output;
  private final StringBuilder milestones = new StringBuilder();
  private final Map<String, Group> groups = new LinkedHashMap<>();
  private volatile boolean finished;
  private String finishedReport;

  private static final class Duration {
    long total, max;
    int calls;
  }

  private static final class Group {
    final Map<String, Duration> durations = new LinkedHashMap<>();
    final Map<String, Long> counts = new LinkedHashMap<>();
    final LinkedHashSet<String> notes = new LinkedHashSet<>();
  }

  LaunchTiming205(Executor output, LongSupplier clock, Consumer<String> log) {
    this.output = output;
    this.clock = clock;
    this.log = log;
    started = now();
  }

  long now() { return clock.getAsLong(); }

  static LaunchTiming205 current() {
    LaunchTiming205 active = THREAD.get();
    return active != null && !active.finished ? active : null;
  }

  static final class Binding implements AutoCloseable {
    private final LaunchTiming205 previous;
    private Binding(LaunchTiming205 owner) {
      previous = THREAD.get();
      THREAD.set(owner);
    }
    @Override public void close() {
      if (previous == null) THREAD.remove();
      else THREAD.set(previous);
    }
  }

  Binding bind() { return new Binding(this); }

  static final class Span implements AutoCloseable {
    private static final Span INACTIVE = new Span(null, null, null, 0);
    private final LaunchTiming205 owner;
    private final String category, name;
    private final long start;
    private Span(LaunchTiming205 owner, String category, String name, long start) {
      this.owner = owner;
      this.category = category;
      this.name = name;
      this.start = start;
    }
    @Override public void close() {
      if (owner != null) owner.since(category, name, start);
    }
  }

  static Span span(String category, String name) {
    LaunchTiming205 owner = current();
    return owner == null ? Span.INACTIVE : new Span(owner, category, name, owner.now());
  }

  static long begin(String category, String name) {
    LaunchTiming205 owner = current();
    return owner == null ? 0 : owner.now();
  }

  static void end(String category, String name, long start) {
    if (start == 0) return;
    LaunchTiming205 owner = current();
    if (owner != null) owner.since(category, name, start);
  }

  // Use the owning Activity for waits that start and end on different threads.
  void since(String category, String name, long start) {
    long elapsed = now() - start;
    synchronized (this) {
      if (finished || start == 0 || elapsed < 0) return;
      Duration stat = group(category).durations.computeIfAbsent(name, key -> new Duration());
      stat.total += elapsed;
      stat.max = Math.max(stat.max, elapsed);
      stat.calls++;
    }
  }

  static void count(String category, String name, long delta) {
    LaunchTiming205 owner = current();
    if (owner == null) return;
    synchronized (owner) {
      if (owner.finished) return;
      Map<String,Long> counts = owner.group(category).counts;
      counts.put(name, counts.getOrDefault(name, 0L) + delta);
    }
  }

  static void note(String category, String detail) {
    LaunchTiming205 owner = current();
    if (owner == null) return;
    synchronized (owner) {
      if (!owner.finished) owner.group(category).notes.add(detail);
    }
  }

  private Group group(String category) { return groups.computeIfAbsent(category, key -> new Group()); }

  synchronized void mark(String stage) {
    if (!finished) milestones.append("\n").append(stage).append("  ")
        .append((now() - started) / 1_000_000L).append(" ms");
  }

  void finish() {
    synchronized (this) {
      if (finished) return;
      mark("Tap to continue ready");
      finished = true;
    }
    // Keeping each entry short preserves full diagnostic output on Android's log buffer.
    output.execute(() -> {
      for (String line : report().split("\n")) if (!line.isEmpty()) log.accept(line);
    });
  }

  private static String ms(long nanos) {
    long hundredths = (nanos + 5_000L) / 10_000L;
    long fraction = hundredths % 100L;
    return (hundredths / 100L) + "." + (fraction < 10L ? "0" : "") + fraction;
  }

  synchronized String report() {
    if (finishedReport != null) return finishedReport;
    StringBuilder text = new StringBuilder("\nStartup time since Activity creation").append(milestones);
    text.append("\n\nStartup breakdown").append(finished ? "" : " (in progress)")
        .append("\nDurations are elapsed milliseconds. Nested and concurrent work overlaps. Repeated calls show total and longest.\n");
    for (Map.Entry<String, Group> entry : groups.entrySet()) {
      Group group = entry.getValue();
      text.append('\n').append(entry.getKey()).append('\n');
      for (String note : group.notes) text.append("  ").append(note).append('\n');
      for (Map.Entry<String, Duration> row : group.durations.entrySet()) {
        Duration stat = row.getValue();
        text.append("  ").append(row.getKey()).append("  ").append(ms(stat.total)).append(" ms");
        if (stat.calls > 1) text.append(" (").append(stat.calls).append(" calls, longest ")
            .append(ms(stat.max)).append(" ms)");
        text.append('\n');
      }
      for (Map.Entry<String, Long> row : group.counts.entrySet())
        text.append("  ").append(row.getKey()).append("  ").append(row.getValue()).append('\n');
    }
    String report = text.toString();
    if (finished) finishedReport = report;
    return report;
  }
}
