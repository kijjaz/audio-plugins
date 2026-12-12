---
name: juce-ui-unicode-safety
description: >-
  Prevents garbled UTF-8 mojibake and missing-glyph tofu boxes in JUCE C++ plugin UIs
  across macOS, Windows, and Linux. Use whenever writing or editing JUCE UI labels,
  tooltips, ComboBox items, custom LookAndFeel text, or Graphics::drawText calls.
---

# JUCE C++ UI Unicode & Glyph Safety Standard

This skill prevents corrupted text (`â€¢`, `â€”`, `â€“`, `â–º`, or `□` missing-glyph boxes) in JUCE audio plugin UIs across macOS, Windows, and Linux.

---

## 🚨 Why Raw UTF-8 Literals Break in JUCE

1. **`juce::String(const char*)` Assumes Pure 7-Bit ASCII:**
   - Passing a raw UTF-8 C++ string literal such as `"10 ms – 6.0 s"`, `"Tone • Space"`, or `"► "` directly into `juce::String` triggers a `jassert` in Debug builds and interprets each UTF-8 byte as **ISO-8859-1 (Latin-1)** in Release builds — turning `•` into `â€¢`, `–` into `â€“`, `—` into `â€”`, and `►` into `â–º`.
2. **Cross-Platform Fallback Fonts Lack Geometric Symbols:**
   - Symbols like `●`, `◆`, `►`, `↔`, `✓`, or `🎲` frequently render as empty tofu rectangles (`□`) on Windows or minimal Linux setups depending on system fallback fonts.

---

## ✅ Mandatory Rules for JUCE UI Text & Icons

1. **Keep All C++ String Literals Pure 7-Bit ASCII (`0x20..0x7E`):**
   - Use `-` or `to` instead of en-dash `–` (`"10 ms - 6.0 s"`).
   - Use `--` or `:` or `|` instead of em-dash `—` and bullet `•` (`"Partials | Sustain | Release"`).
   - Use `<->` or `->` instead of `↔` / `→` (`"Wood <-> Air"`, `"Vel -> Tone"`).
   - Use `>` instead of `►` in text strings.
2. **Draw Geometric Badges & Icons with `juce::Graphics` Vector Primitives:**
   - Never rely on font glyphs for legend dots (`●`), diamonds (`◆`), arrows (`►`), or dice icons:
     - Circle badge: `g.fillEllipse(x, y, d, d);`
     - Diamond badge: `juce::Path p; p.startNewSubPath(cx, cy - r); p.lineTo(cx + r, cy); p.lineTo(cx, cy + r); p.lineTo(cx - r, cy); p.closeSubPath(); g.fillPath(p);`
     - Play/Pointer triangle: `juce::Path p; p.addTriangle(x1, y1, x2, y2, x3, y3); g.fillPath(p);`
3. **If Non-ASCII UTF-8 Text Is Explicitly Required (e.g. Units like `Ω` or Accented Names):**
   - **ALWAYS** wrap the literal explicitly in `juce::String::fromUTF8(...)` or `juce::CharPointer_UTF8(...)` using hex escapes (e.g. `juce::String::fromUTF8("600 \xCE\xA9")`), NEVER raw `juce::String("...")`.

---

## 🧪 Automated Pre-Build Verification Command

Before building or releasing any JUCE plugin, run this one-liner against `Source/` to verify zero raw non-ASCII C++ code lines exist outside comments:

```bash
python3 -c '
import glob, sys
bad = 0
for p in sorted(glob.glob("plugins/<Plugin>/Source/**/*.*", recursive=True)):
    for i, line in enumerate(open(p, "rb"), 1):
        s = line.decode("utf-8", "replace")
        if s.lstrip().startswith(("//", "*")):
            continue
        if any(ord(c) > 127 for c in s):
            print(f"NON-ASCII LITERAL: {p}:{i}: {s.strip()}")
            bad += 1
sys.exit(1 if bad else 0)
'
```
