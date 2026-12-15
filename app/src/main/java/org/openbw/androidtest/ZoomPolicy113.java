package org.openbw.androidtest;

/** A single zoom gate shared by touch, mouse, controller, settings and save restore. */
final class ZoomPolicy113 {
  static float limit(boolean allowed, float requested) {
    if (!allowed || Float.isNaN(requested) || Float.isInfinite(requested)) return 1;
    return Math.max(.5f, Math.min(3, requested));
  }

  static float next(float current) {
    for (float value : new float[]{.5f, .67f, 1, 1.25f, 1.5f, 2})
      if (value > current + .005f) return value;
    return .5f;
  }
}
