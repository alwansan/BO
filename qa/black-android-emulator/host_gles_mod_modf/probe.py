#!/usr/bin/env python3
"""Independent host software GLES 3 signed-quarter mod/modf test, not Android."""
import ctypes as C
import hashlib
import json
import os
from pathlib import Path
import platform
import struct
import sys

HERE = Path(__file__).resolve().parent
W = H = 8
V = C.c_void_p
I = C.c_int32
U = C.c_uint32
B = C.c_ubyte
P = C.POINTER
EGL_NONE = 0x3038
GL_NO_ERROR = 0
GL_FRAMEBUFFER = 0x8D40
GL_TEXTURE_2D = 0x0DE1
GL_COLOR_ATTACHMENT0 = 0x8CE0
GL_COLOR_ATTACHMENT1 = 0x8CE1
GL_RGBA8I = 0x8D8E
GL_RGBA_INTEGER = 0x8D99
GL_INT = 0x1404

def oracle():
    planes = [[], []]
    for y in range(H):
        for x in range(W):
            qs = (2*x-y-5, 2*y-x-5)
            ds = (1 << ((x+y)%3), 1 << ((x+2*y+1)%3))
            wholes = tuple((-1 if q < 0 else 1)*(abs(q)//4) for q in qs)
            fractions = tuple(q-4*w for q,w in zip(qs,wholes))
            remainders = tuple(q % (4*d) for q,d in zip(qs,ds))
            planes[0].extend(remainders+fractions)
            planes[1].extend(wholes+qs)
    return planes

def digest(values):
    return hashlib.sha256(struct.pack("<" + "i"*len(values), *values)).hexdigest()

def self_test():
    p0,p1 = oracle()
    assert len(p0)==len(p1)==256
    assert p0[:4]==[3,3,-1,-1] and p1[:4]==[-1,-1,-5,-5]
    assert p0[-4:]==[2,2,2,2] and p1[-4:]==[0,0,2,2]
    for j in range(2):
        values = [p0[k+j] for k in range(0,256,4)]
        fractions = [p0[k+j+2] for k in range(0,256,4)]
        assert min(values)==0 and max(values)>3
        assert min(fractions)==-3 and max(fractions)==3
        assert all(-128<=v<=127 for v in p0+p1)
    assert digest(p0)!=digest(p1)
    for plane in (p0,p1):
        changed = plane.copy()
        changed[0] += 1
        assert digest(changed)!=digest(plane)
    print(json.dumps({"oracleSelfTestPassed":True,"expectedPixelsPerAttachment":64,
                      "expectedIntComponents":512,"expectedHashes":[digest(p0),digest(p1)],
                      "hostGlesExecuted":False},sort_keys=True))

class Blocked(Exception):
    def __init__(self, code):
        self.code=code

def need(ok, code):
    if not ok:
        raise Blocked(code)

def bind(lib, name, restype, *argtypes):
    try:
        f=getattr(lib,name)
    except AttributeError:
        raise Blocked("required_symbol_missing")
    f.restype=restype
    f.argtypes=list(argtypes)
    return f

def run(report):
    # Process-local software rendering selection; no configuration files or device access changes.
    os.environ["LIBGL_ALWAYS_SOFTWARE"]="1"
    os.environ["EGL_PLATFORM"]="surfaceless"
    report["stage"]="library_admission"
    try:
        egl=C.CDLL("libEGL.so.1")
        gl=C.CDLL("libGLESv2.so.2")
    except OSError:
        raise Blocked("preinstalled_egl_or_gles_unavailable")
    report["librariesLoaded"]=True
    query=bind(egl,"eglQueryString",C.c_char_p,V,I)
    getdisplay=bind(egl,"eglGetPlatformDisplay",V,U,V,P(C.c_ssize_t))
    init=bind(egl,"eglInitialize",U,V,P(I),P(I))
    terminate=bind(egl,"eglTerminate",U,V)
    api=bind(egl,"eglBindAPI",U,U)
    choose=bind(egl,"eglChooseConfig",U,V,P(I),P(V),I,P(I))
    pbuffer=bind(egl,"eglCreatePbufferSurface",V,V,V,P(I))
    context=bind(egl,"eglCreateContext",V,V,V,V,P(I))
    current=bind(egl,"eglMakeCurrent",U,V,V,V,V)
    dsurface=bind(egl,"eglDestroySurface",U,V,V)
    dcontext=bind(egl,"eglDestroyContext",U,V,V)
    eglerr=bind(egl,"eglGetError",U)
    display=surface=ctx=None
    initialized=made_current=False
    try:
        report["stage"]="surfaceless_admission"
        extensions=(query(None,0x3055) or b"").split()
        need(b"EGL_MESA_platform_surfaceless" in extensions,"surfaceless_extension_missing")
        display=getdisplay(0x31DD,None,None)
        need(bool(display),"surfaceless_display_unavailable")
        major,minor=I(),I()
        need(init(display,C.byref(major),C.byref(minor))!=0,"egl_initialize_failed")
        initialized=True
        report["eglVersion"]=[major.value,minor.value]
        vendor=query(display,0x3053) or b""
        need(vendor.startswith(b"Mesa"),"mesa_vendor_not_observed")
        need(api(0x30A0)!=0,"egl_bind_es_failed")
        attrs=(I*13)(0x3033,1,0x3040,0x40,0x3024,8,0x3023,8,0x3022,8,0x3021,8,EGL_NONE)
        config,count=V(),I()
        need(choose(display,attrs,C.byref(config),1,C.byref(count))!=0 and count.value>=1,
             "es3_pbuffer_config_unavailable")
        surface=pbuffer(display,config,(I*5)(0x3057,W,0x3056,H,EGL_NONE))
        need(bool(surface),"pbuffer_creation_failed")
        ctx=context(display,config,None,(I*3)(0x3098,3,EGL_NONE))
        need(bool(ctx),"es3_context_creation_failed")
        need(current(display,surface,surface,ctx)!=0,"make_current_failed")
        made_current=True
        geterror=bind(gl,"glGetError",U)
        def check(code):
            error=geterror()
            if error!=GL_NO_ERROR:
                report["glError"]=error
                raise Blocked(code)
        gs=bind(gl,"glGetString",C.c_char_p,U)
        renderer=(gs(0x1F01) or b"").lower()
        report["rendererClass"]="llvmpipe" if b"llvmpipe" in renderer else "softpipe" if b"softpipe" in renderer else "other"
        check("gl_string_query_failed")
        need(report["rendererClass"] in ("llvmpipe","softpipe"),"software_renderer_not_observed")
        need((gs(0x1F02) or b"").startswith(b"OpenGL ES 3."),"es3_version_not_observed")
        check("gl_version_query_failed")
        report["softwareEs3ContextVerified"]=True
        def fn(name, restype, *args):
            return bind(gl,name,restype,*args)
        create_shader=fn("glCreateShader",U,U)
        source=fn("glShaderSource",None,U,I,P(C.c_char_p),P(I))
        compile_shader=fn("glCompileShader",None,U)
        shaderiv=fn("glGetShaderiv",None,U,U,P(I))
        delete_shader=fn("glDeleteShader",None,U)
        create_program=fn("glCreateProgram",U)
        attach=fn("glAttachShader",None,U,U)
        link=fn("glLinkProgram",None,U)
        programiv=fn("glGetProgramiv",None,U,U,P(I))
        use=fn("glUseProgram",None,U)
        delete_program=fn("glDeleteProgram",None,U)
        genf=fn("glGenFramebuffers",None,I,P(U))
        bindf=fn("glBindFramebuffer",None,U,U)
        delf=fn("glDeleteFramebuffers",None,I,P(U))
        gen=fn("glGenTextures",None,I,P(U))
        bindt=fn("glBindTexture",None,U,U)
        storage=fn("glTexStorage2D",None,U,I,U,I,I)
        parameter=fn("glTexParameteri",None,U,U,I)
        deltex=fn("glDeleteTextures",None,I,P(U))
        attachtex=fn("glFramebufferTexture2D",None,U,U,U,U,I)
        buffers=fn("glDrawBuffers",None,I,P(U))
        fstatus=fn("glCheckFramebufferStatus",U,U)
        genvao=fn("glGenVertexArrays",None,I,P(U))
        bindvao=fn("glBindVertexArray",None,U)
        delvao=fn("glDeleteVertexArrays",None,I,P(U))
        viewport=fn("glViewport",None,I,I,I,I)
        disable=fn("glDisable",None,U)
        draw=fn("glDrawArrays",None,U,I,I)
        readbuffer=fn("glReadBuffer",None,U)
        read=fn("glReadPixels",None,I,I,I,I,U,U,V)
        clear=fn("glClearBufferiv",None,U,I,P(I))
        shaders=[]
        program=U(0)
        fbo=U(0)
        textures=(U*2)()
        vao=U(0)
        try:
            report["stage"]="shader_compile"
            for filename,kind in (("probe.vert",0x8B31),("probe.frag",0x8B30)):
                shader=create_shader(kind)
                check("create_shader_error")
                need(shader!=0,"create_shader_zero")
                shaders.append(shader)
                text=(HERE/filename).read_bytes()
                need(0<len(text)<=4096,"shader_source_size")
                src=C.c_char_p(text)
                source(shader,1,C.byref(src),None)
                compile_shader(shader)
                ok=I()
                shaderiv(shader,0x8B81,C.byref(ok))
                check("shader_compile_api_error")
                need(ok.value==1,"shader_compile_failed")
            report["shaderStagesCompiled"]=2
            report["stage"]="program_link"
            program.value=create_program()
            check("create_program_error")
            need(program.value!=0,"create_program_zero")
            for shader in shaders:
                attach(program.value,shader)
            link(program.value)
            ok=I()
            programiv(program.value,0x8B82,C.byref(ok))
            check("program_link_api_error")
            need(ok.value==1,"program_link_failed")
            report["programLinked"]=True
            report["stage"]="integer_framebuffer"
            genf(1,C.byref(fbo))
            bindf(GL_FRAMEBUFFER,fbo.value)
            gen(2,textures)
            check("object_generation_error")
            need(fbo.value!=0 and all(textures) and textures[0]!=textures[1],"object_generation_zero")
            for i in range(2):
                bindt(GL_TEXTURE_2D,textures[i])
                storage(GL_TEXTURE_2D,1,GL_RGBA8I,W,H)
                parameter(GL_TEXTURE_2D,0x2801,0x2600)
                parameter(GL_TEXTURE_2D,0x2800,0x2600)
                attachtex(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+i,GL_TEXTURE_2D,textures[i],0)
            attachments=(U*2)(GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1)
            buffers(2,attachments)
            check("framebuffer_setup_error")
            need(fstatus(GL_FRAMEBUFFER)==0x8CD5,"framebuffer_incomplete")
            check("framebuffer_status_error")
            report["signedIntegerAttachments"]=2
            report["stage"]="draw"
            genvao(1,C.byref(vao))
            need(vao.value!=0,"vao_zero")
            bindvao(vao.value)
            use(program.value)
            viewport(0,0,W,H)
            for cap in (0x0BE2,0x0B71,0x0C11,0x0B44,0x0BD0):
                disable(cap)
            sentinel=(I*4)(-99,-99,-99,-99)
            for i in range(2):
                clear(0x1800,i,sentinel)
            check("draw_setup_error")
            draw(0x0004,0,3)
            check("draw_error")
            report["drawCalls"]=1
            report["stage"]="readback"
            expected=oracle()
            results=[]
            for i in range(2):
                readbuffer(GL_COLOR_ATTACHMENT0+i)
                pixels=(I*(W*H*4))()
                read(0,0,W,H,GL_RGBA_INTEGER,GL_INT,C.cast(pixels,V))
                check("readback_error")
                actual=list(pixels)
                mismatches=sum(a!=b for a,b in zip(actual,expected[i]))
                results.append({"attachment":i,"pixels":W*H,"components":len(actual),
                                "mismatchedComponents":mismatches,"actualSha256":digest(actual),
                                "expectedSha256":digest(expected[i])})
                report["readbacks"]=results
            need(all(r["mismatchedComponents"]==0 for r in results),"pixel_oracle_mismatch")
            report["hostModModfVerified"]=True
        finally:
            bindvao(0)
            use(0)
            bindf(GL_FRAMEBUFFER,0)
            bindt(GL_TEXTURE_2D,0)
            if vao.value: delvao(1,C.byref(vao))
            if fbo.value: delf(1,C.byref(fbo))
            deltex(2,textures)
            if program.value: delete_program(program.value)
            for shader in shaders: delete_shader(shader)
            cleanup_error=geterror()
            report["glCleanupError"]=cleanup_error
            if cleanup_error!=0 and report["hostModModfVerified"]:
                report["hostModModfVerified"]=False
                raise Blocked("gl_cleanup_error")
    finally:
        if display and initialized:
            ok=True
            if made_current: ok=bool(current(display,None,None,None)) and ok
            if ctx: ok=bool(dcontext(display,ctx)) and ok
            if surface: ok=bool(dsurface(display,surface)) and ok
            ok=bool(terminate(display)) and ok
            report["eglCleanupSucceeded"]=ok
            report["eglCleanupError"]=eglerr()
            if (not ok or report["eglCleanupError"]!=0x3000) and report["hostModModfVerified"]:
                report["hostModModfVerified"]=False
                raise Blocked("egl_cleanup_error")

def main(output):
    if (os.environ.get("GITHUB_ACTIONS")!="true" or os.environ.get("GITHUB_REPOSITORY")!="alwansan/BO"
        or os.environ.get("GITHUB_REF")!="refs/heads/qa/black-android-emulator"
        or platform.machine()!="x86_64" or os.geteuid()==0):
        raise SystemExit("exact non-root hosted x86_64 lab branch required")
    report={"schema":1,"evidenceKind":"host_mesa_software_gles3_mod_modf",
            "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
            "hostMachine":"x86_64","librariesLoaded":False,"softwareEs3ContextVerified":False,
            "rendererClass":None,"eglVersion":None,"shaderStagesCompiled":0,"programLinked":False,
            "signedIntegerAttachments":0,"drawCalls":0,"readbacks":[],"hostModModfVerified":False,
            "glError":None,"glCleanupError":None,"eglCleanupSucceeded":None,"eglCleanupError":None,
            "packageInstallAttempted":False,"permissionsChanged":False,"sdkProvisionAttempted":False,
            "emulatorExecuted":False,"guestBootObserved":False,"androidShaderExecuted":False,
            "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
            "privateAssetsUsed":False,"historicalRootCauseVerified":False,"rawDriverStringsRetained":False,
            "stage":"not_started","outcome":"not_started"}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_software_pixel_oracle_pass" if report["hostModModfVerified"] else "host_oracle_not_verified"
    except Blocked as exc:
        report["hostModModfVerified"]=False
        report["outcome"]=exc.code
    except (OSError,ValueError,C.ArgumentError):
        report["hostModModfVerified"]=False
        report["outcome"]="bounded_host_api_exception"
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostModModfVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
