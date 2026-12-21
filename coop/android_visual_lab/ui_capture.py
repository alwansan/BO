"""Bounded fresh UI dumps; never reuse an earlier capture after dump failure."""
import secrets
import time
import xml.etree.ElementTree as ET


def fresh_ui_xml(adb, stem, attempts=4, pause=time.sleep):
    # A failed cleanup must never make an earlier dialog eligible for a tap.
    capture = secrets.token_hex(12)
    for attempt in range(attempts):
        path = f"/sdcard/{stem}-{capture}-{attempt}.xml"
        try:
            adb("shell", "uiautomator", "dump", path, check=False)
            xml = adb("exec-out", "cat", path, check=False)
        finally:
            adb("shell", "rm", "-f", path, check=False)
        try:
            root = ET.fromstring(xml)
            if root.tag == "hierarchy":
                return xml
        except ET.ParseError:
            pass
        if attempt + 1 < attempts:
            pause(1)
    raise RuntimeError("Fresh UI hierarchy unavailable after bounded retries")
