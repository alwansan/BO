# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Copy reviewed generated units with paired callbacks; never edit originals."""
import argparse
import hashlib
from pathlib import Path
import re

BUILDERS=("00152180","001521BD","0015233A","0015238D")
# Hashes of single reviewed generated statements; no original bodies exported.
SPEC={
 "000BA6DC":("ef9419e58b7839baaf63a71cdc1c8d2a6ea37d3bb8b019b76c383e2756db19bf",("000BA6B0",)),
 "001525A3":("b181820531584a0a94f402df0a3433e7f288ad6a016649e16006557c9ac7e555",BUILDERS),
 "001523C2":("3f046ac40d3b8b0491c1c198750355e80ff6fe63b4ad43ecfcf5e74a8ded263b",BUILDERS),
 "0014158C":("b31115c3dc8e09d0f65a5081692d95bcba31beb8da5ec965da8b92dd27faec2b",("00141560",)),
 "00148197":("d12cde74b87af630b73bc4b93c5d1e57763129177e3d3496c7a24199b48e59e6",("001480F0",)),
 "0014819E":("105fd7a65a9fbb61a700efd47ee14b758eec3a7c40d4c047a047d82203c558ff",("001480F0",)),
 "00152390":("7cf32bed3d1ace35e62595c21143917396e85185db409899ab0db20c0314041b",BUILDERS),
 "000BA65D":("04b96fe963c94656a2a1e8d30337166678d8d382cbb12f9c1895045b9e866f37",("000BA640",)),
 "000BBBCD":("04b96fe963c94656a2a1e8d30337166678d8d382cbb12f9c1895045b9e866f37",("000BBBB0",)),
 "00141800":("b31115c3dc8e09d0f65a5081692d95bcba31beb8da5ec965da8b92dd27faec2b",("001417B0",)),
 "000B9C4E":("fc9597186b6153002d3f162dfb38943796981bee2290f27601a016846eda6f7d",("000B9B30",)),
}
UNITS=("x86_recomp.19.cpp","x86_recomp.20.cpp","x86_recomp.34.cpp","x86_recomp.35.cpp")
DECL=("struct X86Context;\n"
      "void PrivateSoundTransitionSite(unsigned,unsigned,const X86Context&) noexcept;\n")


def patch_generated(text,spec):
    if "PrivateSoundTransitionSite" in text:
        raise ValueError("generated source already instrumented")
    lines=text.splitlines(keepends=True)
    scope=None
    seen=set()
    for i,line in enumerate(lines):
        entry=re.match(r"X86_FUNC\(__imp__sub_([0-9A-F]{8})\)",line)
        if entry:
            scope=entry[1]
        if line.startswith("X86_WEAK_FUNC"):
            scope=None
        marker=re.match(r"\s*// ([0-9A-F]{8}) ",line)
        if not marker or marker[1] not in spec:
            continue
        site=marker[1]
        digest,scopes=spec[site]
        if scope not in scopes or (site,scope) in seen or i+1>=len(lines):
            raise ValueError("generated instruction scope drift")
        body=lines[i+1]
        if hashlib.sha256(body.strip().encode()).hexdigest()!=digest:
            raise ValueError("generated instruction statement drift")
        seen.add((site,scope))
        lines[i+1]=(f"\tPrivateSoundTransitionSite(0x{site}u,0u,ctx);\n"+
                    body+
                    f"\tPrivateSoundTransitionSite(0x{site}u,1u,ctx);\n")
    required={(site,scope) for site,(_,scopes) in spec.items() for scope in scopes}
    if seen!=required:
        raise ValueError("missing generated instruction site")
    return DECL+"".join(lines)


def patch_initialization(text):
    before="    const unsigned ticket=enabled?g_naturalSoundInit.Begin(root,manager,ledger):0;"
    after="        NaturalSoundInitPrint(g_naturalSoundInit.End(ticket,after,witness,true));"
    if text.count(before)!=1 or text.count(after)!=1 or "PrivateSoundTransitionInitialization" in text:
        raise ValueError("natural initialization authored anchor drift")
    text=text.replace(before,before+"\n"
        "    if(ticket) PrivateSoundTransitionInitialization(0,ticket,root,manager,nullptr);",1)
    return text.replace(after,
        "        const auto transitionReport=g_naturalSoundInit.End(ticket,after,witness,true);\n"
        "        NaturalSoundInitPrint(transitionReport);\n"
        "        PrivateSoundTransitionInitialization(1,ticket,after,manager,&transitionReport);",1)

def patch_restart_host(text):
    anchor='    if (std::getenv("BO_HEADLESS_PROP_TRACE")) {\n'
    if (text.count(anchor)!=1 or "BO_HEADLESS_SOUND_TRANSITION_RESTART" in text or
        text.count('if (pause && (gates & 12u)==12u) QueuePrivateNativeRestart(ui);')!=1):
        raise ValueError("existing native restart host anchor drift")
    # Original private P1 script yields to the ALREADY existing pause/restart
    # branch after the original controls-available witness plus120frames.
    # No new guest call, game write, menu handler or loader is added.
    return text.replace(anchor,
        '    if (std::getenv("BO_HEADLESS_PROP_TRACE") &&\n'
        '        !(std::getenv("BO_HEADLESS_SOUND_TRANSITION_RESTART") &&\n'
        '          controls && frame>=controls+120u)) {\n',1)

def restore(generated,destination,probe,host_source=None):
    if destination.exists():
        raise ValueError("fresh generated output required")
    original=probe.read_text()
    anchor='#include "natural_sound_init_observer.inc"'
    include='#include "sound_transition_observer.inc"'
    if original.count(anchor)!=1 or include in original:
        raise ValueError("authored probe anchor drift")
    initializer=probe.parent/"natural_sound_init_observer.inc"
    init_result=patch_initialization(initializer.read_text())
    host_result=patch_restart_host(host_source.read_text()) if host_source else None
    if host_result and (probe.parent/"host.cpp").exists():
        raise ValueError("fresh host destination required")
    outputs={}
    found=set()
    for unit in UNITS:
        text=(generated/unit).read_text()
        subset={site:entry for site,entry in SPEC.items()
                if re.search(r"// "+site+r" ",text)}
        if not subset:
            raise ValueError("generated unit drift")
        found.update(subset)
        outputs[unit]=patch_generated(text,subset)
    if found!=set(SPEC):
        raise ValueError("missing reviewed source")
    resources=("sound_transition_audit.hpp","sound_transition_observer.inc")
    source=Path(__file__).parent
    for name in resources:
        if (probe.parent/name).exists():
            raise ValueError("fresh observer destinations required")
    # Every anchor/file validated above. Only NEW generated units and disposable
    # authored probe/include destinations are written.
    destination.mkdir()
    for name,text in outputs.items():
        (destination/name).write_text(text)
    for name in resources:
        (probe.parent/name).write_bytes((source/name).read_bytes())
    initializer.write_text(init_result)
    probe.write_text(original.replace(anchor,include+"\n"+anchor,1))
    if host_result:
        (probe.parent/"host.cpp").write_text(host_result)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generated",type=Path,required=True)
    parser.add_argument("--destination",type=Path,required=True)
    parser.add_argument("--probe",type=Path,required=True)
    parser.add_argument("--host-source",type=Path)
    args=parser.parse_args()
    restore(args.generated,args.destination,args.probe,args.host_source)
