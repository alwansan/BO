package org.blacklab.hwtransfer;
import android.app.Application;
import android.content.Context;
import android.hardware.HardwareBuffer;
import android.os.Build;
import android.os.Process;
import android.system.Os;
import org.json.JSONObject;

final class BufferOps {
    static final String PACKAGE="org.blacklab.hwtransfer";
    static final int W=13,H=9,COUNT=W*H*4;
    static final long USAGE=HardwareBuffer.USAGE_CPU_READ_OFTEN|HardwareBuffer.USAGE_CPU_WRITE_OFTEN;
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","width","height","layers","format","cpuUsageVerified","descStride","lockCode","planeCount","pixelStride","rowStride","bytesWritten","bytesMatched","hash","unlockCode","acquired","released"};
    private static native long[] observe(HardwareBuffer b,int gen,boolean write,int uid,int pid);
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    static boolean owned(Context ctx,boolean worker){
        int uid=Process.myUid();
        return PACKAGE.equals(ctx.getPackageName())&&(PACKAGE+(worker?":worker":"")).equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);
    }
    static boolean metadata(HardwareBuffer b){
        return b!=null&&!b.isClosed()&&b.getWidth()==W&&b.getHeight()==H&&b.getLayers()==1
            &&b.getFormat()==HardwareBuffer.RGBA_8888&&(b.getUsage()&USAGE)==USAGE;
    }
    static long hash(int g){
        long h=2166136261L;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<4;c++)
            h=((h^((g*71+x*13+y*29+c*37)&255))*16777619L)&0xffffffffL;
        return h;
    }
    static JSONObject phase(Context ctx,boolean worker,String label,HardwareBuffer b,int gen,boolean write)throws Exception{
        need(owned(ctx,worker)&&metadata(b));Thread caller=Thread.currentThread();int tid=Process.myTid();
        long id=b.getId();
        long[] v=observe(b,gen,write,Process.myUid(),Process.myPid());
        need(v!=null&&v.length==FIELDS.length&&v[9]>=W&&v[9]<=4096);
        long stride=v[9];
        long[] expected={62,8,1,1,W,H,1,1,1,stride,0,1,4,4L*stride,
            write?COUNT:0,write?0:COUNT,write?0:hash(gen),0,1,1};
        for(int i=0;i<FIELDS.length;i++)need(v[i]==expected[i]);
        boolean retained=metadata(b)&&b.getId()==id&&Thread.currentThread()==caller&&Process.myTid()==tid&&owned(ctx,worker);
        need(retained);
        JSONObject n=new JSONObject(),p=new JSONObject();
        for(int i=0;i<FIELDS.length;i++)n.put(FIELDS[i],v[i]);
        p.put("phase",label);p.put("process",worker?"worker":"client");p.put("native",n);p.put("callerAndWrapperRetained",retained);
        return p;
    }
}
