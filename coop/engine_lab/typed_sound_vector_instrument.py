# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Add typed 4-byte owner-vector observations to NEW private copies only."""
import argparse
import hashlib
from pathlib import Path
import re
from sound_transition_instrument import BUILDERS, SPEC as BASE_SPEC, restore as install_base, patch_initialization as base_patch_init

STORE="3f046ac40d3b8b0491c1c198750355e80ff6fe63b4ad43ecfcf5e74a8ded263b"
ZERO="04b96fe963c94656a2a1e8d30337166678d8d382cbb12f9c1895045b9e866f37"
SPEC={
 "000BA6DC":("ef9419e58b7839baaf63a71cdc1c8d2a6ea37d3bb8b019b76c383e2756db19bf",("000BA6B0",)),
 "0014D101":(STORE,("0014D0B0",)), "0014D162":(STORE,("0014D0B0",)),
 "0014D1F5":(STORE,("0014D0B0",)),
 "00153114":(ZERO,("001530B0",)), "0015316C":(ZERO,("001530B0",)),
 "001531CF":("4c76f2e45a3e706c8c57cb403e6ce8e538d865a7f96b4d2d5fb6bdacb1c79cab",("001530B0",)),
 "0015311A":("58b76c9cafc6bd517bfd94d74a0bf08d1e180920e909711669aea7882015c1a9",("001530B0",)),
 "00153172":("58b76c9cafc6bd517bfd94d74a0bf08d1e180920e909711669aea7882015c1a9",("001530B0",)),
 "001531D6":("9c30560de86eee1e7bb6e540dcd7c031207422dc38c9f8a7bf4e3892f49f6e4a",("001530B0",)),
 "001525A3":("b181820531584a0a94f402df0a3433e7f288ad6a016649e16006557c9ac7e555",BUILDERS),
 "001523C2":(STORE,BUILDERS),
 "00148197":("d12cde74b87af630b73bc4b93c5d1e57763129177e3d3496c7a24199b48e59e6",("001480F0",)),
 "0014819E":("105fd7a65a9fbb61a700efd47ee14b758eec3a7c40d4c047a047d82203c558ff",("001480F0",)),
}
# Reuse the already reviewed exact original word-write anchors; no guessed ABI.
OWNERLESS_CLEAR_SITES=("000BA65D","000BBBCD","000B9C4E")
SPEC.update({site:BASE_SPEC[site] for site in OWNERLESS_CLEAR_SITES})
UNITS=("x86_recomp.19.cpp","x86_recomp.20.cpp","x86_recomp.34.cpp","x86_recomp.35.cpp")
ABI={
 "000BA6B0":("a3c91c4e478234bfff81298a747d82544511e2a3152e8b878da4d353c87a7383","000BA6B0"),
 "000BA6B1":("9330c26d08da1f6ec2a767d2d39ab4fbec483b0abd685c58e43fa66af230c137","000BA6B0"),
 "0014D0FC":("4e54db49f23f157b575e5251ac72e1c1b7832dd00684c6ba4a983a5e613350a4","0014D0B0"),
 "0014D15D":("b24fcf074e5260199bef5f4c49856c7e4cc3368f6e607d5021ee831c48cc5963","0014D0B0"),
 "0014D1F0":("facaf89400c405078fe01d8b87564cffcb4c2e13f7fb071989bd9bb9d1750736","0014D0B0"),
 "001530B3":("239778c77607b25ad0b24777a03187f334aab3090a56e26ffeb86fe2e89d475b","001530B0"),
}


def validate_abi(texts,spec=ABI):
    seen=set()
    for text in texts:
        lines=text.splitlines()
        scope=None
        for i,line in enumerate(lines):
            m=re.match(r"X86_FUNC\(__imp__sub_([0-9A-F]{8})\)",line)
            if m:
                scope=m[1]
            marker=re.match(r"\s*// ([0-9A-F]{8}) ",line)
            if not marker or marker[1] not in spec:
                continue
            site=marker[1]; digest,expected=spec[site]
            if (site in seen or scope!=expected or i+1==len(lines) or
                hashlib.sha256(lines[i+1].strip().encode()).hexdigest()!=digest):
                raise ValueError("typed saved-register/caller ABI drift")
            seen.add(site)
    if seen!=set(spec):
        raise ValueError("missing typed ABI anchor")


def augment(text,spec):
    if "PrivateTypedSoundSite" in text:
        raise ValueError("duplicate typed instrumentation")
    lines=text.splitlines(keepends=True)
    seen=set()
    scope=None
    for i,line in enumerate(lines):
        entry=re.match(r"X86_FUNC\(__imp__sub_([0-9A-F]{8})\)",line)
        if entry:
            scope=entry[1]
        if line.startswith("X86_WEAK_FUNC"):
            scope=None
        marker=re.match(r"\s*// ([0-9A-F]{8}) ",line)
        if not marker or marker[1] not in spec:
            continue
        site=marker[1]; digest,scopes=spec[site]
        if scope not in scopes or (site,scope) in seen:
            raise ValueError("typed instruction scope drift")
        # An existing lab callback may precede the original statement. Match its
        # reviewed hash, never replace the old callback or duplicate the original.
        candidates=[j for j in range(i+1,min(i+4,len(lines)))
                    if hashlib.sha256(lines[j].strip().encode()).hexdigest()==digest]
        if len(candidates)!=1:
            raise ValueError("typed original statement drift")
        j=candidates[0]; body=lines[j]
        lines[j]=(f"\tPrivateTypedSoundSite(0x{site}u,0u,ctx);\n"+body+
                  f"\tPrivateTypedSoundSite(0x{site}u,1u,ctx);\n")
        seen.add((site,scope))
    required={(site,scope) for site,(_,scopes) in spec.items() for scope in scopes}
    if seen!=required:
        raise ValueError("missing typed source site")
    return ("struct X86Context;\n"
            "void PrivateTypedSoundSite(unsigned,unsigned,const X86Context&) noexcept;\n"+
            "".join(lines))


def patch_init(text):
    if "PrivateTypedSoundInitialization" in text:
        raise ValueError("duplicate typed initialization instrumentation")
    for phase,anchor in (
        (0,"    if(ticket) PrivateSoundTransitionInitialization(0,ticket,root,manager,nullptr);"),
        (1,"        PrivateSoundTransitionInitialization(1,ticket,after,manager,&transitionReport);")):
        if text.count(anchor)!=1:
            raise ValueError("typed initialization anchor drift")
        call=anchor.replace("PrivateSoundTransitionInitialization","PrivateTypedSoundInitialization")
        text=text.replace(anchor,anchor+"\n"+call,1)
    return text


def install(generated,destination,probe,host):
    if destination.exists():
        raise ValueError("fresh generated destination required")
    validate_abi((generated/unit).read_text() for unit in UNITS)
    # Validate all new source bodies BEFORE the base installer writes private copies.
    patch_init(base_patch_init((probe.parent/"natural_sound_init_observer.inc").read_text()))
    for unit in UNITS:
        text=(generated/unit).read_text()
        subset={k:v for k,v in SPEC.items() if re.search("// "+k+" ",text)}
        augment(text,subset)
    for name in ("typed_sound_vector_audit.hpp","typed_sound_vector_observer.inc"):
        if (probe.parent/name).exists():
            raise ValueError("fresh typed observer destination required")
    install_base(generated,destination,probe,host)
    replacements={}
    for unit in UNITS:
        text=(destination/unit).read_text()
        subset={k:v for k,v in SPEC.items() if re.search("// "+k+" ",text)}
        replacements[unit]=augment(text,subset)
    init=probe.parent/"natural_sound_init_observer.inc"
    init_result=patch_init(init.read_text())
    anchor='#include "sound_transition_observer.inc"'
    text=probe.read_text()
    if text.count(anchor)!=1:
        raise ValueError("typed include anchor drift")
    for unit,patched in replacements.items():
        (destination/unit).write_text(patched)
    source=Path(__file__).parent
    for name in ("typed_sound_vector_audit.hpp","typed_sound_vector_observer.inc"):
        (probe.parent/name).write_bytes((source/name).read_bytes())
    init.write_text(init_result)
    probe.write_text(text.replace(anchor,'#include "typed_sound_vector_observer.inc"\n'+anchor,1))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("generated","destination","probe","host-source"):
        parser.add_argument("--"+name,type=Path,required=True)
    args=parser.parse_args()
    install(args.generated,args.destination,args.probe,args.host_source)
