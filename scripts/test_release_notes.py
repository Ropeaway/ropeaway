#!/usr/bin/env python3
"""python3 -I scripts/test_release_notes.py: the release notes keep each platform's lines apart."""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import release_notes as rn, release_support as rs

assert rn.keep("fix: a thing (Android)", "android") and not rn.keep("fix: a thing (Android)", "desktop")
assert rn.keep("fix: a thing (Windows)", "desktop") and not rn.keep("fix: a thing (Windows)", "android")
assert rn.keep("fix: both (Android) (Windows)", "android") and rn.keep("fix: both (Android) (Windows)", "desktop")
assert rn.keep("feat: no tag", "android") and rn.keep("feat: no tag", "desktop")
assert not rn.keep("fix: build only (dev)", "android") and not rn.keep("fix: build only (dev)", "desktop")
assert rn.strip_tags("fix: x (Android) (#1)") == "fix: x (#1)"
kt = rn.WHATSNEW.read_text(encoding="utf-8")
notes = rn.whats_new("0.4.96", kt)
assert notes["NEW"] and notes["FIXES"], notes
body = rn.android_body("0.4.96", "otherwurld/ropeaway", kt, rs.README.read_text(encoding="utf-8"))
assert "### On Android" in body and "Linux:" not in body and "Windows:" not in body
assert "What plays where" not in body
print("release_notes: ok")
