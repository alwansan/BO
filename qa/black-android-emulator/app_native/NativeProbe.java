package org.blacklab.nativeprobe;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import org.json.JSONArray;
import org.json.JSONObject;

/** Synthetic offscreen JNI/Vulkan instrumentation, not game or UI code. */
public final class NativeProbe extends Instrumentation {
    private static native long[] cpuReport();
    private static native String draw(boolean host);

    @Override public void onCreate(Bundle arguments) {
        super.onCreate(arguments);
        start();
    }

    private static String knownAbi(String value) {
        if ("x86_64".equals(value) || "arm64-v8a".equals(value)) return value;
        return "other";
    }
    private static String knownKernel(String value) {
        if ("x86_64".equals(value) || "aarch64".equals(value)) return value;
        return "other";
    }
    private static boolean drawPass(JSONObject d, String role) throws Exception {
        int colored=d.getInt("trianglePixels"), clear=d.getInt("clearPixels");
        return role.equals(d.getString("role")) && d.getInt("returnCode")==0
            && "pixel_oracle_pass".equals(d.getString("stage")) && d.getInt("vkResult")==0
            && d.getLong("apiVersion")>=4194304L && d.getInt("width")==32 && d.getInt("height")==32
            && colored>=260 && colored<=310 && colored+clear==1024 && d.getInt("otherPixels")==0
            && d.getBoolean("centerMatches") && d.getBoolean("cornersClear")
            && d.getBoolean("drawReadbackVerified") && !d.getBoolean("unresolvedSubmit");
    }
    private boolean execute(JSONObject r) throws Exception {
        r.put("boundary","identity");
        r.put("outcome","identity_or_abi_rejected");
        r.put("appUidVerified",false); r.put("process64Bit",false);
        r.put("primaryAbi","other"); r.put("kernelArch","other");
        r.put("libraryLoaded",false); r.put("nativeMachine",0); r.put("pointerBytes",0);
        r.put("nativeUidMatches",false); r.put("nativePidMatches",false);
        r.put("cpuIterations",0); r.put("cpuHostChecksum",0L); r.put("cpuGuestChecksum",0L);
        r.put("cpuVerified",false);
        JSONArray draws=new JSONArray();
        r.put("draws",draws);
        Context context=getTargetContext();
        int uid=Process.myUid();
        boolean appUid="org.blacklab.nativeprobe".equals(context.getPackageName())
            && uid>=10000 && uid==context.getApplicationInfo().uid;
        boolean process64=Process.is64Bit();
        String abi=knownAbi(Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0]);
        String kernel=knownKernel(Os.uname().machine);
        r.put("appUidVerified",appUid); r.put("process64Bit",process64);
        r.put("primaryAbi",abi); r.put("kernelArch",kernel);
        int expected="x86_64".equals(abi)&&"x86_64".equals(kernel)?62:
            ("arm64-v8a".equals(abi)&&"aarch64".equals(kernel)?183:0);
        if (!appUid || !process64 || expected==0) return false;
        r.put("boundary","library_load");
        System.loadLibrary("blackappnative");
        r.put("libraryLoaded",true);
        r.put("boundary","jni_cpu");
        r.put("outcome","cpu_mismatch");
        long[] c=cpuReport();
        if (c==null || c.length!=7) return false;
        r.put("nativeMachine",c[0]); r.put("pointerBytes",c[1]);
        r.put("nativeUidMatches",c[2]==uid); r.put("nativePidMatches",c[3]==Process.myPid());
        r.put("cpuIterations",c[4]); r.put("cpuHostChecksum",c[5]); r.put("cpuGuestChecksum",c[6]);
        boolean cpu=c[0]==expected && c[1]==8 && c[2]==uid && c[3]==Process.myPid()
            && c[4]==4096 && c[5]==4142101520L && c[6]==2425424578L;
        r.put("cpuVerified",cpu);
        if (!cpu) return false;
        r.put("outcome","vulkan_mismatch");
        for (boolean host:new boolean[]{true,false}) {
            String role=host?"host":"guest";
            r.put("boundary",host?"vulkan_host":"vulkan_guest");
            JSONObject d=new JSONObject(draw(host));
            draws.put(d);
            // On an unresolved fence or any other failure do not issue a second draw.
            if (!drawPass(d,role)) return false;
        }
        r.put("boundary","complete");
        r.put("outcome","pass");
        return true;
    }

    @Override public void onStart() {
        JSONObject r=new JSONObject();
        boolean ok=false;
        try {
            ok=execute(r);
        } catch (Exception | LinkageError e) {
            try {
                r.put("outcome",e instanceof LinkageError?"linkage_error":"runtime_error");
            } catch (Exception ignored) {
                // Missing structured result is rejected by the host oracle.
            }
        }
        Bundle result=new Bundle();
        result.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,result);
    }
}
