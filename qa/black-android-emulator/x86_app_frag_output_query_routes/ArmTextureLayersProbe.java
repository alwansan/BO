package org.blacklab.x86fragoutputqueryroutes;
import android.app.Activity;
import android.app.Application;
import android.app.Instrumentation;
import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.system.Os;
import org.json.JSONArray;
import org.json.JSONObject;
/** Constant single and dual explicit output query and pixel diagnostic. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.x86fragoutputqueryroutes";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","singleDraws","dualDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","singleDisabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","procQueryAttempts","procQueryNoErrorCount","eventCount"};
    static final long[] EXPECTED={62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,9,1,3,2,1,6,6,1,1,4,4,256,2220020165L,256,1946587589,256,2373505477L,256,3616466373L,1024,256,1,9,1,1,1,1,1,1,6,6,28};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=56;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=28);
        reportCheckpoint(phase+3);lastNativePhase=phase;
    }
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    static final String[] QUERY_FIELDS={"singleFirstLocationCategory","singleFirstErrorCategory","singleSecondAbsentLocationCategory","singleSecondAbsentErrorCategory","singleMissingLocationCategory","singleMissingErrorCategory","dualFirstLocationCategory","dualFirstErrorCategory","dualSecondLocationCategory","dualSecondErrorCategory","dualMissingLocationCategory","dualMissingErrorCategory","procSingleFirstLocationCategory","procSingleFirstErrorCategory","procSingleSecondAbsentLocationCategory","procSingleSecondAbsentErrorCategory","procSingleMissingLocationCategory","procSingleMissingErrorCategory","procDualFirstLocationCategory","procDualFirstErrorCategory","procDualSecondLocationCategory","procDualSecondErrorCategory","procDualMissingLocationCategory","procDualMissingErrorCategory","procAvailabilityCategory","procLookupEglErrorCategory"};
    static JSONObject queryReport(long[] v,int offset)throws Exception{
        JSONObject q=new JSONObject();
        long available=v[offset+24],eglError=v[offset+25];
        need(available>=0&&available<=2&&eglError>=0&&eglError<=2&&(available==0)==(eglError==0));
        boolean single=v[offset]!=0,dual=v[offset+6]!=0;need(!dual||single);
        need(!single||(available==2&&eglError==1));
        for(int i=0;i<24;i+=2){
            long l=v[offset+i],e=v[offset+i+1];
            need(l>=0&&l<=4&&e>=0&&e<=2&&(l==0)==(e==0)&&((l!=0)==(i%12<6?single:dual)));
            q.put(QUERY_FIELDS[i],l);q.put(QUERY_FIELDS[i+1],e);
        }
        q.put(QUERY_FIELDS[24],available);q.put(QUERY_FIELDS[25],eglError);
        return q;
    }
    boolean owned(){
        Context ctx=getTargetContext();int uid=Process.myUid();
        try{return PACKAGE.equals(ctx.getPackageName())&&PACKAGE.equals(Application.getProcessName())
            &&uid>=10000&&uid==ctx.getApplicationInfo().uid&&Process.is64Bit()
            &&Build.SUPPORTED_ABIS.length>0&&"x86_64".equals(Build.SUPPORTED_ABIS[0])&&"x86_64".equals(Os.uname().machine);}
        catch(Exception e){return false;}
    }
    @Override public void onStart(){
        boolean ok=false,identity=false,loaded=false,callerRetained=false;
        JSONObject r=new JSONObject(),nativeData=new JSONObject();JSONArray trace=new JSONArray();
        JSONObject nativeDiagnostic=null,outputQueries=null;
        try{
            reportCheckpoint(0);identity=owned();need(identity);reportCheckpoint(1);
            Thread caller=Thread.currentThread();int tid=Process.myTid();
            System.loadLibrary("blackx86fragoutputqueryroutes");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==28){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=28&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                outputQueries=queryReport(v,2);
            }
            need(v.length==FIELDS.length+28+26);
            outputQueries=queryReport(v,FIELDS.length+28);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=28);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==28&&lastNativePhase==28&&nativeDiagnostic==null);
            need(outputQueries.getInt("procAvailabilityCategory")==2&&outputQueries.getInt("procLookupEglErrorCategory")==1);
            for(int i=1;i<24;i+=2)need(outputQueries.getInt(QUERY_FIELDS[i])==1);
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<28;i++)need(v[FIELDS.length+i]==i+1);
            ok=true;
        }catch(Exception|LinkageError e){ok=false;}
        try{r.put("outcome",ok?"pass":"incomplete");r.put("identityVerified",identity);r.put("libraryLoaded",loaded);
            r.put("javaCallerRetained",callerRetained);r.put("native",nativeData);r.put("trace",trace);
            r.put("lastCompletedPhase",lastNativePhase);r.put("nativeDiagnostic",nativeDiagnostic==null?JSONObject.NULL:nativeDiagnostic);
            r.put("outputQueries",outputQueries==null?JSONObject.NULL:outputQueries);}
        catch(Exception e){ok=false;}
        Bundle out=new Bundle();out.putString("reportJson",r.toString());finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,out);
    }
}
