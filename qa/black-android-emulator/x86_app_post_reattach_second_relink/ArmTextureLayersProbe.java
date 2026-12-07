package org.blacklab.x86secondrelink;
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
/** Detach shared fragment after relink and upload; retain both executables. */
public final class ArmTextureLayersProbe extends Instrumentation {
    static final String PACKAGE="org.blacklab.x86secondrelink";
    static final String[] FIELDS={"machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","initialDraws","returnedFirstProgramDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","disabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","uniformWrites","uniformReadbackMatches","vertexBufferCreated","vertexAttributeVerified","activeInterfaceCountsVerified","activeInterfaceMaxNameLengthsVerified","activeInterfaceRecordsVerified","enumeratedLocationsVerified","arrayLocationsVerified","inactiveProgramElementReadbacks","bulkUniformCalls","bulkUniformElementsReadbacks","read4Matches","read4Hash","read5Matches","read5Hash","programIsolationChecks","currentProgramElementReadbacks","secondProgramDraws","secondProgramLocationsVerified","returnedFirstProgramVerified","distinctProgramsVerified","matchingShaderAttachments","read6Matches","read6Hash","read7Matches","read7Hash","read8Matches","read8Hash","read9Matches","read9Hash","read10Matches","read10Hash","read11Matches","read11Hash","read12Matches","read12Hash","read13Matches","read13Hash","preRelinkProgramStateChecks","preRelinkElementReadbacks","isolatedRelinkCalls","postRelinkProgramStateChecks","freshLocationChecks","retainedLocationChecks","zeroElementReadbacks","zeroComponentsVerified","retainedElementReadbacks","retainedBindingVerified","retainedBeforeUploadDraws","zeroBeforeUploadDraws","updatedProgramDraws","retainedAfterUploadDraws","preclearBytes","preclearHash","positiveRelinkUploads","positiveRelinkElementReadbacks","fragmentSourceChecks","sharedFragmentRecompiles","postRelinkDetachCalls","postDetachBindingChecks","postDetachProgramStateChecks","postDetachShaderStateChecks","postDetachLocationChecks","postDetachElementReadbacks","reattachCalls","reattachStateChecks","reattachShaderChecks","reattachGuardChecks","reattachADraws","reattachBDraws","read14Matches","read14Hash","read15Matches","read15Hash","read16Matches","read16Hash","read17Matches","read17Hash","secondRelinkCalls","secondRelinkStateChecks","secondRelinkShaderChecks","secondRelinkGuardChecks","secondFreshLocationChecks","secondPreclearBytes","secondPreclearHash","secondRetainedBeforeDraws","secondZeroDraws","secondPositiveDraws","secondRetainedAfterDraws","read18Matches","read18Hash","read19Matches","read19Hash","read20Matches","read20Hash","read21Matches","read21Hash","read22Matches","read22Hash","read23Matches","read23Hash","read24Matches","read24Hash","read25Matches","read25Hash","eventCount"};
    static final long[] EXPECTED={62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,53,1,2,2,1,6,6,1,1,26,26,256,2220020165L,256,1946587589,256,4056601029L,256,1946587589,6656,3328,1,9,1,1,1,1,1,1,4,8,1,13,2,2,2,2,1,4,4,8,256,2220020165L,256,1946587589,2,4,1,1,1,1,2,256,2220020165L,256,1946587589,256,2464626629L,256,1946587589,256,167740357,256,1946587589,256,2220020165L,256,1946587589,2,4,1,2,1,1,2,8,4,1,1,1,1,1,256,1645400517,1,2,2,1,1,2,4,4,14,28,1,4,4,4,1,1,256,2220020165L,256,1946587589,256,167740357,256,1946587589,1,6,6,6,1,256,1645400517,1,1,1,1,256,167740357,256,1946587589,256,2464626629L,256,1946587589,256,3043829189L,256,1946587589,256,167740357,256,1946587589,29};
    private native long[] observe(int uid,int pid,int tid);
    static final int MAX_CHECK_SITE=143;
    private int lastNativePhase=-1;
    private void reportCheckpoint(int checkpoint){
        Bundle status=new Bundle();status.putInt("blacklabCheckpoint",checkpoint);sendStatus(100,status);
    }
    private void nativeCheckpoint(int phase){
        need(phase==lastNativePhase+1&&phase>=0&&phase<=29);
        reportCheckpoint(phase+3);lastNativePhase=phase;
    }
    @Override public void onCreate(Bundle args){super.onCreate(args);start();}
    static void need(boolean ok){if(!ok)throw new IllegalStateException();}
    static final String[] QUERY_FIELDS={"uniformActiveLocationCategory","uniformActiveErrorCategory","uniformAbsentLocationCategory","uniformAbsentErrorCategory","attributeActiveLocationCategory","attributeActiveErrorCategory","attributeAbsentLocationCategory","attributeAbsentErrorCategory","fragmentActiveLocationCategory","fragmentActiveErrorCategory","fragmentAbsentLocationCategory","fragmentAbsentErrorCategory","activeUniformCountCategory","activeUniformCountErrorCategory","activeUniformMaxNameLengthCategory","activeUniformMaxNameLengthErrorCategory","activeUniformReturnedLengthCategory","activeUniformSizeCategory","activeUniformTypeCategory","activeUniformNameMatchCategory","activeUniformBufferGuardCategory","activeUniformEnumerationErrorCategory","activeUniformRequeryLocationCategory","activeUniformRequeryExactLocationCategory","activeUniformRequeryErrorCategory","activeAttributeCountCategory","activeAttributeCountErrorCategory","activeAttributeMaxNameLengthCategory","activeAttributeMaxNameLengthErrorCategory","activeAttributeReturnedLengthCategory","activeAttributeSizeCategory","activeAttributeTypeCategory","activeAttributeNameMatchCategory","activeAttributeBufferGuardCategory","activeAttributeEnumerationErrorCategory","activeAttributeRequeryLocationCategory","activeAttributeRequeryExactLocationCategory","activeAttributeRequeryErrorCategory","arrayZeroLocationCategory","arrayZeroAliasCategory","arrayZeroErrorCategory","arrayOneLocationCategory","arrayOneDistinctCategory","arrayOneErrorCategory","arrayOutOfRangeLocationCategory","arrayOutOfRangeErrorCategory"};
    static JSONObject queryReport(long[] v,int offset)throws Exception{
        JSONObject q=new JSONObject();boolean observed=v[offset]!=0;
        for(int i=0;i<12;i+=2){
            long l=v[offset+i],e=v[offset+i+1];
            need(l>=0&&l<=5&&e>=0&&e<=2&&(l==0)==(e==0)&&((l!=0)==observed));
            q.put(QUERY_FIELDS[i],l);q.put(QUERY_FIELDS[i+1],e);
        }
        int[] maxima={4,2,4,2,3,2,2,2,2,2,5,2,2};
        int[][] stages={{0,2},{2,4},{4,10},{10,13}};
        boolean previous=observed;
        for(int group=0;group<2;group++){
            int base=12+group*13;
            for(int[] stage:stages){
                boolean seen=v[offset+base+stage[0]]!=0;
                need(!seen||previous);
                boolean passed=seen;
                for(int i=stage[0];i<stage[1];i++){
                    long value=v[offset+base+i];
                    need(value>=0&&value<=maxima[i]&&((value!=0)==seen));
                    q.put(QUERY_FIELDS[base+i],value);
                    long expected=i==0?2:i==10?v[offset+(group==0?0:4)]:1;
                    passed=passed&&value==expected;
                }
                previous=passed;
            }
        }
        int[] arrayMaxima={5,2,2,5,2,2,5,2};
        boolean arraySeen=v[offset+38]!=0;
        need(!arraySeen||previous);
        for(int i=0;i<8;i++){
            long value=v[offset+38+i];
            need(value>=0&&value<=arrayMaxima[i]&&((value!=0)==arraySeen));
            q.put(QUERY_FIELDS[38+i],value);
        }
        return q;
    }
    static boolean arrayMatches(JSONObject q)throws Exception{
        int base=q.getInt(QUERY_FIELDS[0]),zero=q.getInt(QUERY_FIELDS[38]),one=q.getInt(QUERY_FIELDS[41]);
        return zero==base&&zero>=2&&zero<=4&&one>=2&&one<=4&&(one!=zero||zero==4)
            &&q.getInt(QUERY_FIELDS[39])==1&&q.getInt(QUERY_FIELDS[40])==1&&q.getInt(QUERY_FIELDS[42])==1
            &&q.getInt(QUERY_FIELDS[43])==1&&q.getInt(QUERY_FIELDS[44])==1&&q.getInt(QUERY_FIELDS[45])==1;
    }
    static boolean controlsMatch(JSONObject q)throws Exception{
        for(int i=1;i<12;i+=2)if(q.getInt(QUERY_FIELDS[i])!=1)return false;
        for(int group=0;group<2;group++)for(int i=0;i<13;i++){
            int expected=i==0?2:i==10?q.getInt(QUERY_FIELDS[group==0?0:4]):1;
            if(q.getInt(QUERY_FIELDS[12+group*13+i])!=expected)return false;
        }
        int u=q.getInt(QUERY_FIELDS[0]);
        return arrayMatches(q)&&u>=2&&u<=4&&q.getInt(QUERY_FIELDS[2])==1&&q.getInt(QUERY_FIELDS[4])==3&&q.getInt(QUERY_FIELDS[6])==1&&q.getInt(QUERY_FIELDS[8])>=1&&q.getInt(QUERY_FIELDS[8])<=4&&q.getInt(QUERY_FIELDS[10])>=1&&q.getInt(QUERY_FIELDS[10])<=4;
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
            System.loadLibrary("blackx86secondrelink");loaded=true;reportCheckpoint(2);
            long[] v=observe(Process.myUid(),Process.myPid(),tid);
            callerRetained=Thread.currentThread()==caller&&Process.myTid()==tid&&owned();
            need(v!=null);
            if(v.length==48){
                need(v[0]==lastNativePhase&&v[0]>=0&&v[0]<=29&&v[1]>=1&&v[1]<=MAX_CHECK_SITE);
                nativeDiagnostic=new JSONObject();
                nativeDiagnostic.put("lastCompletedPhase",v[0]);nativeDiagnostic.put("failedCheck",v[1]);
                outputQueries=queryReport(v,2);
            }
            need(v.length==FIELDS.length+29+46);
            outputQueries=queryReport(v,FIELDS.length+29);
            for(int i=0;i<FIELDS.length;i++)nativeData.put(FIELDS[i],v[i]);
            int events=(int)v[FIELDS.length-1];need(events>=0&&events<=29);
            for(int i=0;i<events;i++)trace.put(v[FIELDS.length+i]);
            need(callerRetained&&events==29&&lastNativePhase==29&&nativeDiagnostic==null);
            need(controlsMatch(outputQueries));
            for(int i=0;i<FIELDS.length;i++)need(v[i]==EXPECTED[i]);
            for(int i=0;i<29;i++)need(v[FIELDS.length+i]==i+1);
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
