// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;
/** Source-matched original game-thread HOST only: queue TLS PREPARE, not READY.
 * This class has no game-engine, network or Android dependencies.
 */
final class RoomOriginalHostStagePrepareGate {
    private static final long FRESH_NS=60000000000L;
    private int sourceEpisode,level=-1,stage=-1,preparedEpisode,nextEpoch;
    private long observedAtNs,preparedRevision;
    void reset(){sourceEpisode=preparedEpisode=nextEpoch=0;level=stage=-1;
        observedAtNs=preparedRevision=0;}
    boolean observe(int episode,int level,int stage,long nowNs){
        if(episode<=0||level<0||level>8||stage<0||stage>15||nowNs<=0||
           (sourceEpisode>0&&episode<sourceEpisode))return false;
        if(episode==sourceEpisode){
            if(level!=this.level||stage!=this.stage)return false;
            observedAtNs=nowNs;return false;
        }
        sourceEpisode=episode;this.level=level;this.stage=stage;
        observedAtNs=nowNs;return true;
    }
    int nextOffer(long revision,int humans,boolean hasTicket,long nowNs){
        return nextOfferInternal(revision,humans,hasTicket,nowNs,false);
    }
    // Only a separately captured explicit withdrawal/retry intent may use
    // the same source episode and roster again. No READY is inferred.
    int nextExplicitRetry(long revision,int humans,boolean hasTicket,long nowNs){
        return nextOfferInternal(revision,humans,hasTicket,nowNs,true);
    }
    private int nextOfferInternal(long revision,int humans,boolean hasTicket,
                                  long nowNs,boolean retry){
        boolean alreadyOffered=preparedEpisode==sourceEpisode&&preparedRevision==revision;
        if(sourceEpisode<=0||level<0||level>7||stage<0||stage>15||
           revision<=0||humans<1||humans>3||hasTicket||
           observedAtNs<=0||nowNs<observedAtNs||
           nowNs-observedAtNs>FRESH_NS||nextEpoch==Integer.MAX_VALUE||
           alreadyOffered!=retry)return 0;
        return nextEpoch+1; // NOT original local episode; HOST story epoch.
    }
    boolean markOffered(long revision,int epoch){
        if(revision<=0||sourceEpisode<=0||nextEpoch==Integer.MAX_VALUE||
           epoch<=0||epoch!=nextEpoch+1)return false;
        preparedEpisode=sourceEpisode;preparedRevision=revision;nextEpoch=epoch;
        return true;
    }
    // A HOST pressing START in a room of 2–4 humans may create an
    // authenticated first-original-stage (level_00/stg_0001) PREPARE
    // before the real original level begins.
    // Does NOT launch the original game or imply any scene was loaded.
    int nextTwoPhoneFirstStageEpoch(long revision,int remoteHumans,
                                    boolean hasTicket){
        if(revision<=0||(remoteHumans<1||remoteHumans>3)||hasTicket||
           nextEpoch==Integer.MAX_VALUE)return 0;
        return nextEpoch+1;
    }
    boolean markTwoPhoneFirstStageOffered(long revision,int epoch){
        if(revision<=0||epoch<=0||epoch!=nextEpoch+1)return false;
        nextEpoch=epoch;
        preparedRevision=revision;
        // Same original episode cannot be implicitly re-offered at a
        // different stage by a subsequent normal original source tick.
        preparedEpisode=sourceEpisode;
        return true;
    }
    // START may have been offered before any original source existed.
    // Once its exact live pending ticket is independently matched to
    // level 0/stage 1, associate that already-issued epoch with the
    // observed episode. Do not create or consume another story epoch.
    // Otherwise withdrawing START could immediately auto-offer it again.
    boolean matchTwoPhoneFirstStageSource(long revision,int epoch,int episode){
        if(revision<=0||revision!=preparedRevision||epoch<=0||epoch!=nextEpoch||
           episode<=0||episode!=sourceEpisode||level!=0||stage!=1)return false;
        preparedEpisode=episode;
        return true;
    }
    int level(){return level;}
    int stage(){return stage;}
}