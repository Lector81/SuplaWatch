#!/usr/bin/env python3
"""Przygotowuje pliki wydania: SuplaWatch.bin i podpisany opis suplawatch.txt.
Uzycie: podpisz.py firmware.bin klucz_prywatny.pem folder_wyjsciowy   (wymaga programu openssl)"""
import hashlib, os, re, shutil, subprocess, sys, tempfile

fw, key, out = sys.argv[1:4]
data = open(fw, "rb").read()
m = re.search(rb"SUPLAWATCH-FW:([0-9]+(?:\.[0-9]+)*)\0", data)
if not m or data[0] != 0xE9 or data[32:36] != b"\x32\x54\xcd\xab":
    sys.exit("To nie jest firmware.bin Supla Watch (nie uzywaj pliku factory).")
text = "SuplaWatch\nversion=%s\nsize=%d\nsha256=%s\n" % (m.group(1).decode(), len(data), hashlib.sha256(data).hexdigest())
with tempfile.NamedTemporaryFile("w", newline="\n", delete=False) as t:
    t.write(text)
sig = subprocess.run(["openssl", "dgst", "-sha256", "-sign", key, t.name], capture_output=True, check=True).stdout
os.unlink(t.name)
os.makedirs(out, exist_ok=True)
open(os.path.join(out, "suplawatch.txt"), "w", newline="\n").write(text + "sig=" + sig.hex() + "\n")
shutil.copyfile(fw, os.path.join(out, "SuplaWatch.bin"))
print("Wersja", m.group(1).decode(), "-> gotowe:", out)
