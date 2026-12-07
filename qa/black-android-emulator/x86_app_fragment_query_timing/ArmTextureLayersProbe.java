package org.blacklab.x86fragmentquerytiming;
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
/** One-program three-stage fragment query timing diagnostic. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.x86fragmentquerytiming";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","initialDraws","updatedDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","disabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","uniformWrites","uniformReadbackMatches","vertexBufferCreated","vertexAttributeVerified","eventCount"};
    static final long[] EXPECTED={62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,9,1,2,1,1,18,18,1,1,4,4,256,2220020165L,256,1946587589,256,2373505477L,256,1946587589,1024,512,1,8,1,1,1,1,1,1,2,2,1,2,30};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=70;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=30);
        reportCheckpoint(phase+3);lastNativePhase=phase;
    }
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    static final String[] QUERY_FIELDS={"uniformActiveLocationCategory","uniformActiveErrorCategory","uniformAbsentLocationCategory","uniformAbsentErrorCategory","attributeActiveLocationCategory","attributeActiveErrorCategory","attributeAbsentLocationCategory","attributeAbsentErrorCategory","fragmentActiveLocationCategory","fragmentActiveErrorCategory","fragmentAbsentLocationCategory","fragmentAbsentErrorCategory","boundUniformActiveLocationCategory","boundUniformActiveErrorCategory","boundUniformAbsentLocationCategory","boundUniformAbsentErrorCategory","boundAttributeActiveLocationCategory","boundAttributeActiveErrorCategory","boundAttributeAbsentLocationCategory","boundAttributeAbsentErrorCategory","boundFragmentActiveLocationCategory","boundFragmentActiveErrorCategory","boundFragmentAbsentLocationCategory","boundFragmentAbsentErrorCategory","postUniformActiveLocationCategory","postUniformActiveErrorCategory","postUniformAbsentLocationCategory","postUniformAbsentErrorCategory","postAttributeActiveLocationCategory","postAttributeActiveErrorCategory","postAttributeAbsentLocationCategory","postAttributeAbsentErrorCategory","postFragmentActiveLocationCategory","postFragmentActiveErrorCategory","postFragmentAbsentLocationCategory","postFragmentAbsentErrorCategory"};
    static JSONObject queryReport(long[] v,int offset)throws Exception{
        JSONObject q=new JSONObject();boolean priorObserved=true;
        for(int group=0;group<36;group+=12){
            boolean observed=v[offset+group]!=0;
            need(!observed||priorObserved);
            for(int i=group;i<group+12;i+=2){
                long l=v[offset+i],e=v[offset+i+1];
                need(l>=0&&l<=5&&e>=0&&e<=2&&(l==0)==(e==0)&&((l!=0)==observed));
                q.put(QUERY_FIELDS[i],l);q.put(QUERY_FIELDS[i+1],e);
            }
            priorObserved=observed;
        }
        return q;
    }
    static boolean controlsMatch(JSONObject q)throws Exception{
        for(int offset=0;offset<36;offset+=12){
            for(int i=offset+1;i<offset+12;i+=2)if(q.getInt(QUERY_FIELDS[i])!=1)return false;
            int u=q.getInt(QUERY_FIELDS[offset]);
            if(!(u>=2&&u<=4&&q.getInt(QUERY_FIELDS[offset+2])==1&&q.getInt(QUERY_FIELDS[offset+4])==3&&q.getInt(QUERY_FIELDS[offset+6])==1&&q.getInt(QUERY_FIELDS[offset+8])>=1&&q.getInt(QUERY_FIELDS[offset+8])<=4&&q.getInt(QUERY_FIELDS[offset+10])>=1&&q.getInt(QUERY_FIELDS[offset+10])<=4))return false;
        }
        return true;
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
            System.loadLibrary("blackx86fragmentquerytiming");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==38){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=30&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                outputQueries=queryReport(v,2);
            }
            need(v.length==FIELDS.length+30+36);
            outputQueries=queryReport(v,FIELDS.length+30);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=30);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==30&&lastNativePhase==30&&nativeDiagnostic==null);
            need(controlsMatch(outputQueries));
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<30;i++)need(v[FIELDS.length+i]==i+1);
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
