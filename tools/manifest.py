#!/usr/bin/env python3
"""Opis dla instalatora w przegladarce (ESP Web Tools). Uzycie: manifest.py factory.bin wersja manifest.json"""
import json, os, sys

fw, ver, out = sys.argv[1:4]
data = open(fw, "rb").read()
if data[0] != 0xE9 or data[12] != 0x0D or ("SUPLAWATCH-FW:%s\0" % ver).encode() not in data or data[0x8000:0x8002] != b"\xaa\x50":
    sys.exit("To nie jest pelny plik factory Supla Watch %s dla ESP32-C6." % ver)
json.dump({
    "name": "Supla Watch", "version": ver, "new_install_prompt_erase": False, "new_install_improv_wait_time": 0,
    "builds": [{"chipFamily": "ESP32-C6", "parts": [{"path": os.path.basename(fw), "offset": 0}]}],
}, open(out, "w"), indent=2)
