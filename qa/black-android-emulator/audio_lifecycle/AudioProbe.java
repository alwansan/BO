package org.blacklab.audioprobe;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.content.Intent;
import android.media.AudioAttributes;
import android.media.AudioDeviceInfo;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.os.Build;
import android.os.Bundle;
import android.os.Process;
import android.os.SystemClock;
import android.system.Os;
import org.json.JSONObject;

/** One generated PCM buffer, one owned static AudioTrack; no capture or volume change. */
public final class AudioProbe extends Instrumentation {
    static final int RATE=48000,FRAMES=12*RATE,MIN_ADVANCE=4800;
    AudioTrack track;
    AudioActivity activity;
    AudioManager manager;
    int routeId=-1;
    @Override public void onCreate(Bundle b){super.onCreate(b);start();}

    private boolean focused(){
        boolean[] v={false};
        runOnMainSync(()->v[0]=activity!=null&&AudioActivity.current==activity&&activity.resumed
            &&!activity.retired&&activity.hasWindowFocus());
        return v[0];
    }
    private boolean awaitFocus(){
        long deadline=SystemClock.elapsedRealtime()+15000;
        while(SystemClock.elapsedRealtime()<deadline){
            if(focused())return true;
            SystemClock.sleep(200);
        }
        return false;
    }
    private long head(){return Integer.toUnsignedLong(track.getPlaybackHeadPosition());}
    private boolean route(){
        if(track.getPlayState()!=AudioTrack.PLAYSTATE_PLAYING)return false;
        AudioDeviceInfo d=track.getRoutedDevice();
        if(d==null||!d.isSink()||d.getType()!=AudioDeviceInfo.TYPE_BUILTIN_SPEAKER)return false;
        boolean listed=false;
        for(AudioDeviceInfo x:manager.getDevices(AudioManager.GET_DEVICES_OUTPUTS))
            if(x.isSink()&&x.getId()==d.getId()&&x.getType()==d.getType())listed=true;
        if(!listed||(routeId>=0&&d.getId()!=routeId))return false;
        routeId=d.getId();return true;
    }
    private boolean advancing(JSONObject r,String label,long from) throws Exception {
        long deadline=SystemClock.elapsedRealtime()+3500;
        long previous=from;
        while(SystemClock.elapsedRealtime()<deadline){
            if(!focused()||track.getPlayState()!=AudioTrack.PLAYSTATE_PLAYING)return false;
            long h=head();
            if(h<previous||h>=FRAMES)return false;
            previous=h;r.put(label+"Head",h);
            boolean routed=route();r.put(label+"RouteVerified",routed);
            if(routed&&h-from>=MIN_ADVANCE)return true;
            SystemClock.sleep(100);
        }
        return false;
    }
    private boolean execute(JSONObject r) throws Exception {
        r.put("boundary","identity");r.put("outcome","identity_rejected");
        for(String k:new String[]{"appUidVerified","process64Bit","ownedForeground","speakerListed",
            "trackConfigured","pcmWriteVerified","initialPlaying","initialRouteVerified","pausedState",
            "pauseStable","resumedPlaying","resumedRouteVerified","sameSpeakerRoute","stoppedState",
            "stopHeadReset","releaseReturned","releasedUninitialized"})r.put(k,false);
        for(String k:new String[]{"initialHead","pauseHead1","pauseHead2","pauseHead3","resumedHead",
            "stopHead","writeSamples","bufferFrames"})r.put(k,-1);
        r.put("primaryAbi","other");r.put("kernelArch","other");
        r.put("sampleRate",RATE);r.put("requestedFrames",FRAMES);r.put("channels",1);r.put("pcmBits",16);
        Context ctx=getTargetContext();int uid=Process.myUid();
        boolean owned="org.blacklab.audioprobe".equals(ctx.getPackageName())&&uid>=10000
            &&uid==ctx.getApplicationInfo().uid;
        boolean bit64=Process.is64Bit();
        String abi=Build.SUPPORTED_ABIS.length==0?"":Build.SUPPORTED_ABIS[0],kernel=Os.uname().machine;
        r.put("appUidVerified",owned);r.put("process64Bit",bit64);
        r.put("primaryAbi","x86_64".equals(abi)?abi:"other");r.put("kernelArch","x86_64".equals(kernel)?kernel:"other");
        if(!owned||!bit64||!"x86_64".equals(abi)||!"x86_64".equals(kernel))return false;
        r.put("boundary","foreground");r.put("outcome","foreground_unverified");
        activity=(AudioActivity)startActivitySync(new Intent(ctx,AudioActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        if(activity==null||!awaitFocus())return false;r.put("ownedForeground",true);

        r.put("boundary","route_admission");r.put("outcome","speaker_unverified");
        manager=(AudioManager)ctx.getSystemService(Context.AUDIO_SERVICE);
        if(manager==null)return false;
        boolean speaker=false;
        for(AudioDeviceInfo d:manager.getDevices(AudioManager.GET_DEVICES_OUTPUTS))
            if(d.isSink()&&d.getType()==AudioDeviceInfo.TYPE_BUILTIN_SPEAKER)speaker=true;
        r.put("speakerListed",speaker);if(!speaker)return false;

        r.put("boundary","track_create");r.put("outcome","track_unverified");
        track=new AudioTrack.Builder()
            .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
            .setAudioFormat(new AudioFormat.Builder().setSampleRate(RATE)
                .setEncoding(AudioFormat.ENCODING_PCM_16BIT).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
            .setBufferSizeInBytes(FRAMES*2).setTransferMode(AudioTrack.MODE_STATIC).build();
        int buffer=track.getBufferSizeInFrames();r.put("bufferFrames",buffer);
        boolean configured=track.getState()==AudioTrack.STATE_NO_STATIC_DATA
            &&track.getSampleRate()==RATE&&track.getChannelCount()==1
            &&track.getAudioFormat()==AudioFormat.ENCODING_PCM_16BIT
            &&track.getPlayState()==AudioTrack.PLAYSTATE_STOPPED&&buffer>=FRAMES;
        r.put("trackConfigured",configured);if(!configured||!focused())return false;

        r.put("boundary","pcm_write");r.put("outcome","write_unverified");
        // 400 Hz synthetic low-amplitude triangle pattern, not music or game sound.
        short[] pcm=new short[FRAMES];
        for(int i=0;i<pcm.length;i++){int q=i%120;pcm[i]=(short)(q<60?-1024+q*34:1024-(q-60)*34);}
        int count=track.write(pcm,0,pcm.length);r.put("writeSamples",count);
        boolean wrote=count==FRAMES&&track.getState()==AudioTrack.STATE_INITIALIZED&&head()==0;
        r.put("pcmWriteVerified",wrote);if(!wrote||!focused())return false;

        r.put("boundary","initial_play");r.put("outcome","play_progress_unverified");
        track.play();boolean playing=track.getPlayState()==AudioTrack.PLAYSTATE_PLAYING;
        r.put("initialPlaying",playing);
        if(!playing||!advancing(r,"initial",0))return false;
        int initialRoute=routeId;

        r.put("boundary","pause");r.put("outcome","pause_unverified");
        track.pause();boolean paused=track.getPlayState()==AudioTrack.PLAYSTATE_PAUSED;
        r.put("pausedState",paused);if(!paused)return false;
        SystemClock.sleep(300);
        long a=head();r.put("pauseHead1",a);SystemClock.sleep(200);
        long b=head();r.put("pauseHead2",b);SystemClock.sleep(200);
        long c=head();r.put("pauseHead3",c);
        boolean stable=focused()&&track.getPlayState()==AudioTrack.PLAYSTATE_PAUSED
            &&a==b&&b==c&&a>=r.getLong("initialHead")&&a<FRAMES;
        r.put("pauseStable",stable);if(!stable)return false;

        r.put("boundary","resume");r.put("outcome","resume_progress_unverified");
        track.play();playing=track.getPlayState()==AudioTrack.PLAYSTATE_PLAYING;r.put("resumedPlaying",playing);
        if(!playing||!advancing(r,"resumed",c))return false;
        boolean same=initialRoute>=0&&routeId==initialRoute;
        r.put("sameSpeakerRoute",same);if(!same||!focused())return false;

        r.put("boundary","stop");r.put("outcome","stop_unverified");
        track.stop();boolean stopped=track.getPlayState()==AudioTrack.PLAYSTATE_STOPPED;
        r.put("stoppedState",stopped);
        long stop=head();r.put("stopHead",stop);
        r.put("stopHeadReset",stop==0);
        return stopped&&stop==0&&focused();
    }
    @Override public void onStart(){
        JSONObject r=new JSONObject();boolean ok=false;
        try{ok=execute(r);}
        catch(Exception e){try{r.put("outcome","runtime_error");}catch(Exception ignored){}}
        finally{
            if(track!=null)try{
                track.release();r.put("releaseReturned",true);
                r.put("releasedUninitialized",track.getState()==AudioTrack.STATE_UNINITIALIZED);
            }catch(Exception e){ok=false;try{r.put("outcome","release_unverified");}catch(Exception ignored){}}
        }
        try{
            if(ok&&r.getBoolean("releaseReturned")&&r.getBoolean("releasedUninitialized")){
                r.put("boundary","complete");r.put("outcome","pass");
            }else if(ok){ok=false;r.put("boundary","release");r.put("outcome","release_unverified");}
        }catch(Exception e){ok=false;}
        Bundle b=new Bundle();b.putString("reportJson",r.toString());
        finish(ok?Activity.RESULT_OK:Activity.RESULT_CANCELED,b);
    }
}
