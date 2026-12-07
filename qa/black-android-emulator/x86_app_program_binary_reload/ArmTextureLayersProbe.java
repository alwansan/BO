package org.blacklab.x86programbinaryreload;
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
/** Source-linked and binary-reloaded program diagnostic. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.x86programbinaryreload";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","initialDraws","updatedDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","disabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","uniformWrites","uniformReadbackMatches","vertexBufferCreated","vertexAttributeVerified","reloadedRead0Matches","reloadedRead0Hash","reloadedRead1Matches","reloadedRead1Hash","reloadedRead2Matches","reloadedRead2Hash","reloadedRead3Matches","reloadedRead3Hash","eventCount"};
    static final long[] EXPECTED={62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,17,1,2,2,1,12,12,2,2,8,8,256,2220020165L,256,1946587589,256,2373505477L,256,1946587589,2048,1024,1,9,1,1,1,1,1,1,4,4,1,4,256,2220020165L,256,1946587589,256,2373505477L,256,1946587589,38};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=79;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=38);
        reportCheckpoint(phase+3);lastNativePhase=phase;
    }
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    static final String[] QUERY_FIELDS={"uniformActiveLocationCategory","uniformActiveErrorCategory","uniformAbsentLocationCategory","uniformAbsentErrorCategory","attributeActiveLocationCategory","attributeActiveErrorCategory","attributeAbsentLocationCategory","attributeAbsentErrorCategory","fragmentActiveLocationCategory","fragmentActiveErrorCategory","fragmentAbsentLocationCategory","fragmentAbsentErrorCategory","reloadedUniformActiveLocationCategory","reloadedUniformActiveErrorCategory","reloadedUniformAbsentLocationCategory","reloadedUniformAbsentErrorCategory","reloadedAttributeActiveLocationCategory","reloadedAttributeActiveErrorCategory","reloadedAttributeAbsentLocationCategory","reloadedAttributeAbsentErrorCategory","reloadedFragmentActiveLocationCategory","reloadedFragmentActiveErrorCategory","reloadedFragmentAbsentLocationCategory","reloadedFragmentAbsentErrorCategory","binaryFormatCountCategory","binaryFormatCountErrorCategory","binaryFormatListErrorCategory","binaryHintErrorCategory","binaryHintValueCategory","binaryHintReadErrorCategory","binaryLengthCategory","binaryLengthErrorCategory","binaryAllocationCategory","binaryReturnedLengthCategory","binaryReturnedFormatCategory","binaryGetErrorCategory","binaryLoadErrorCategory","binaryLinkStatusCategory","binaryLinkStatusErrorCategory","binaryAttachedShaderCountCategory","binaryAttachedShaderErrorCategory"};
    static JSONObject queryReport(long[] v,int offset)throws Exception{
        JSONObject q=new JSONObject();
        for(int group=0;group<24;group+=12){
            boolean observed=v[offset+group]!=0;
            for(int i=group;i<group+12;i+=2){
                long l=v[offset+i],e=v[offset+i+1];
                need(l>=0&&l<=5&&e>=0&&e<=2&&(l==0)==(e==0)&&((l!=0)==observed));
                q.put(QUERY_FIELDS[i],l);q.put(QUERY_FIELDS[i+1],e);
            }
        }
        need(q.getInt(QUERY_FIELDS[12])==0||q.getInt(QUERY_FIELDS[0])!=0);
        int[] maxima={4,2,2,2,3,2,3,2,2,3,2,2,2,3,2,3,2};
        for(int i=0;i<maxima.length;i++){
            long value=v[offset+24+i];need(value>=0&&value<=maxima[i]);q.put(QUERY_FIELDS[24+i],value);
        }
        return q;
    }
    static boolean controlsMatch(JSONObject q)throws Exception{
        for(int offset=0;offset<24;offset+=12){
            for(int i=offset+1;i<offset+12;i+=2)if(q.getInt(QUERY_FIELDS[i])!=1)return false;
            int u=q.getInt(QUERY_FIELDS[offset]);
            if(!(u>=2&&u<=4&&q.getInt(QUERY_FIELDS[offset+2])==1&&q.getInt(QUERY_FIELDS[offset+4])==3&&q.getInt(QUERY_FIELDS[offset+6])==1&&q.getInt(QUERY_FIELDS[offset+8])>=1&&q.getInt(QUERY_FIELDS[offset+8])<=4&&q.getInt(QUERY_FIELDS[offset+10])>=1&&q.getInt(QUERY_FIELDS[offset+10])<=4))return false;
        }
        int[] admitted={2,1,1,1,2,1,2,1,2,2,2,1,1,2,1,2,1};
        for(int i=0;i<admitted.length;i++)if(q.getInt(QUERY_FIELDS[24+i])!=admitted[i])return false;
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
            System.loadLibrary("blackx86programbinaryreload");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==43){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=38&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                outputQueries=queryReport(v,2);
            }
            need(v.length==FIELDS.length+38+41);
            outputQueries=queryReport(v,FIELDS.length+38);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=38);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==38&&lastNativePhase==38&&nativeDiagnostic==null);
            need(controlsMatch(outputQueries));
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<38;i++)need(v[FIELDS.length+i]==i+1);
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
