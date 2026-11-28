# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Instrument a disposable SDK runtime ONLY; never point at an owner input."""
import argparse
from pathlib import Path
import re

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--runtime",required=True,type=Path)
root=parser.parse_args().runtime
if not root.is_dir():raise ValueError("Disposable runtime directory required")
wait_sites=lock_sites=0
for path in sorted(root.rglob("*.cpp")):
    text=path.read_text()
    if "void PrivatePublicationHostWait(unsigned);" in text:
        continue
    changes=[]
    # Balanced call expressions preserve control flow, including single-line if.
    pattern=r"(?:\b\w+(?:(?:->|\.)\w+)*\.(?:wait|wait_for|join)|std::this_thread::sleep_for)\("
    for match in re.finditer(pattern,text):
        start=match.start();pos=match.end();depth=1;quote=None;escape=False
        while depth and pos<len(text):
            c=text[pos]
            if quote:
                if escape:escape=False
                elif c=="\\":escape=True
                elif c==quote:quote=None
            elif c in "'\"":quote=c
            elif c=="(":depth+=1
            elif c==")":depth-=1
            pos+=1
        assert depth==0
        changes.append((start,pos,f"(::PrivatePublicationHostWait({wait_sites}),"+text[start:pos]+")"))
        wait_sites+=1
    # Only plain mutex-expression constructors; unsupported forms remain unmodified.
    for match in re.finditer(r"std::(?:lock_guard|unique_lock)(?:<[^>\n]+>)?\s+\w+\(([\w.:>\-]+)\)",text):
        start,end=match.span(1)
        changes.append((start,end,f"(::PrivatePublicationHostLock({lock_sites}),"+text[start:end]+")"))
        lock_sites+=1
    if not changes:continue
    changes.sort(reverse=True)
    for (start,end,replacement),following in zip(changes,changes[1:]):
        assert following[1]<=start
    for start,end,replacement in changes:text=text[:start]+replacement+text[end:]
    path.write_text("void PrivatePublicationHostWait(unsigned);\nvoid PrivatePublicationHostLock(unsigned);\n"+text)
print("PRIVATE_HOST_WAIT_SITES",wait_sites,"PLAIN_LOCK_SITES",lock_sites)
