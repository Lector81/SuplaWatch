#!/usr/bin/env python3
"""Porownuje rachube hasla w programie (C++), w przegladarce (JS, node) i niezalezna (hashlib). Uzycie: test_auth.py <program test_auth>"""
import hashlib, hmac, os, subprocess, sys
T = sys.argv[1]
js = subprocess.run([T, "js"], capture_output=True, text=True).stdout + "var a=process.argv;console.log(a[2]=='k'?A.klucz(a[3],a[4],10000):A.dowod(a[3],a[4],10000,a[5]))"
open("/tmp/a.js", "w").write(js)
node = lambda *a: subprocess.run(["node", "/tmp/a.js", *a], capture_output=True, text=True, check=True).stdout.strip()
ok = True
for p in ["tajnehaslo", "Zażółć gęślą jaźń 🔑", "x" * 64, "y" * 65, "z" * 200, "  spacje  "]:
    salt = os.urandom(16).hex(); w = os.urandom(16).hex()
    k = hashlib.pbkdf2_hmac("sha256", p.encode(), bytes.fromhex(salt), 10000)
    c = hmac.new(k, b"Client Key", "sha256").digest(); s = hashlib.sha256(c).digest()
    d = bytes(a ^ b for a, b in zip(c, hmac.new(s, w.encode(), "sha256").digest())).hex()
    check = lambda *a: subprocess.run([T, "sprawdz", *a]).returncode == 0
    key = salt + s.hex()
    r = [node("k", p, salt) == s.hex(), node("d", p, salt, w) == d, subprocess.run([T, "klucz", p, salt], capture_output=True, text=True).stdout.strip() == key,
         check(key, w, d), not check(key, os.urandom(16).hex(), d), not check(key, w, node("d", p + "!", salt, w)), not check(key, w, s.hex()), not check(key, w, ""), not check("", w, d)]
    print("ok  " if all(r) else "BLAD", repr(p[:24]), "" if all(r) else r); ok &= all(r)
sys.exit(not ok)
