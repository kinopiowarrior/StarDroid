package org.openbw.androidtest;

import java.util.ArrayDeque;

/** Immutable editor snapshot shared between the UI and render threads. Offsets use Android's UTF-16 units. */
final class EditorState198 {
  final String value;
  final int anchor, caret, compositionStart, compositionEnd, clauseStart, clauseEnd;

  EditorState198(String value, int anchor, int caret, int compositionStart, int compositionEnd,
      int clauseStart, int clauseEnd) {
    this.value = value;
    this.anchor = boundary(value, anchor, anchor > caret);
    this.caret = boundary(value, caret, caret > anchor);
    this.compositionStart = compositionStart < 0 ? -1 : boundary(value, compositionStart, false);
    this.compositionEnd = compositionEnd < 0 ? -1 : boundary(value, compositionEnd, true);
    boolean hasClause = this.compositionStart >= 0 && clauseStart >= this.compositionStart
        && clauseEnd > clauseStart && clauseEnd <= this.compositionEnd;
    this.clauseStart = hasClause ? boundary(value, clauseStart, false) : -1;
    this.clauseEnd = hasClause ? boundary(value, clauseEnd, true) : -1;
  }

  static int boundary(CharSequence value, int index, boolean right) {
    int p = Math.max(0, Math.min(value.length(), index));
    if (p > 0 && p < value.length() && Character.isHighSurrogate(value.charAt(p-1))
        && Character.isLowSurrogate(value.charAt(p))) return right ? p+1 : p-1;
    return p;
  }

  static final class History {
    private static final int LIMIT = 32;
    private final ArrayDeque<EditorState198> undo = new ArrayDeque<>(), redo = new ArrayDeque<>();
    private EditorState198 preedit;

    void edit(EditorState198 before, EditorState198 after, boolean composing) {
      if (composing) {
        if (preedit == null) preedit = before;
        return;
      }
      if (preedit != null) {before = preedit; preedit = null;}
      if (before.value.equals(after.value)) return;
      if (undo.size() == LIMIT) undo.removeFirst();
      undo.addLast(before); redo.clear();
    }

    EditorState198 move(EditorState198 current, boolean forward) {
      if (preedit != null) edit(preedit, current, false);
      ArrayDeque<EditorState198> source = forward ? redo : undo;
      if (source.isEmpty()) return null;
      (forward ? undo : redo).addLast(current);
      return source.removeLast();
    }
  }
}
