// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
package com.racas.black.coop;

import java.util.Arrays;
import java.util.function.Function;
import java.util.function.LongSupplier;

/** CPU-only cache. The current frame must come from the active RoomSession,
 * never the caller or wire. One finite worker, no queued tasks or disk I/O. */
final class RoomNameMaskCache {
    private static final int MAX_MASK=4+768*64;
    // One additional demand-driven attempt per exact cache entry. Invalid
    // or persistently unavailable glyphs must not start a worker each frame.
    private static final long RETRY_NS=1_000_000_000L;
    private static final int MAX_ATTEMPTS=2;
    private final Function<byte[],byte[]> raster;
    private final LongSupplier clock;
    private final Entry[] entries=new Entry[4];
    private int[] scope;
    private boolean busy;
    RoomNameMaskCache(Function<byte[],byte[]> raster){this(raster,System::nanoTime);}
    RoomNameMaskCache(Function<byte[],byte[]> raster,LongSupplier clock){
        this.raster=raster;this.clock=clock;
    }
    private static final class Key {
        final int[] scope;
        final byte[] name;
        Key(int[] scope,byte[] name){this.scope=scope;this.name=name;}
        boolean same(Key other){
            return other!=null&&Arrays.equals(scope,other.scope)&&Arrays.equals(name,other.name);
        }
    }
    private static final class Entry {
        final Key key;
        byte[] mask;
        int attempts;
        long failedAtNs;
        Entry(Key key){this.key=key;}
    }
    private static Key key(int[] f,int peer){
        if(f==null||f.length<55||f[0]!=3||f[1]<=0||f[10]<=0||
           peer<1||peer>4)return null;
        int count=f[11],self=f[9];
        if(count<1||count>3||f.length!=16+39*count||
           self<1||self>count+1||peer>count+1||peer==self||
           f[8]!=(1<<(count+1))-1)return null;
        int mask=1<<(self-1),selected=-1,previous=0;
        for(int i=0;i<count;i++){
            int at=16+6*i,slot=f[at];
            if(slot<=previous||slot>count+1||slot==self)return null;
            previous=slot;
            mask|=1<<(slot-1);
            if(slot==peer){
                if((f[at+5]&4)==0)return null;
                selected=i;
            }
        }
        if(mask!=f[8]||selected<0)return null;
        int at=16+6*count+33*selected,n=f[at];
        if(n<1||n>32)return null;
        byte[] name=new byte[n];
        for(int j=0;j<32;j++){
            int value=f[at+1+j];
            if(value<0||value>255||(j>=n&&value!=0))return null;
            if(j<n)name[j]=(byte)value;
        }
        int[] identity=Arrays.copyOf(f,16);
        identity[10]=0; // Tick and pose may advance without changing the name.
        return new Key(identity,name);
    }
    synchronized void clear(){
        scope=null;
        Arrays.fill(entries,null);
        // Old workers cannot publish into a replacement entry.
        // Keep busy set until the single outstanding worker finishes.
    }
    synchronized byte[] poll(int[] expected,int[] current,int peer){
        Key live=key(current,peer);
        Key wanted=key(expected,peer);
        if(live==null||!live.same(wanted)||current[10]<expected[10])
            return new byte[0];
        if(!Arrays.equals(scope,live.scope)){
            clear();
            scope=live.scope;
        }
        int at=peer-1;
        Entry prior=entries[at];
        final Entry entry;
        if(prior!=null&&prior.key.same(live)){
            if(prior.mask==null)return new byte[0]; // in flight
            if(prior.mask.length!=0)return prior.mask.clone();
            long elapsed=clock.getAsLong()-prior.failedAtNs;
            if(busy||prior.attempts>=MAX_ATTEMPTS||elapsed<RETRY_NS)
                return new byte[0];
            // Same current authorized peer/name: retry without resetting
            // the per-entry attempt count. No timer or extra queued work.
            entry=prior;
        }else{
            entries[at]=null;
            if(busy)return new byte[0];
            entry=new Entry(live);
            entries[at]=entry;
        }
        entry.mask=null;
        entry.attempts++;
        busy=true;
        try{
            Thread worker=new Thread(()->{
                byte[] result=null;
                try{
                    byte[] made=raster.apply(entry.key.name.clone());
                    if(made!=null&&made.length<=MAX_MASK)result=made.clone();
                }catch(RuntimeException unavailable){
                    // Optional label failure cannot modify the body feed.
                }finally{
                    synchronized(RoomNameMaskCache.this){
                        if(entries[at]==entry){
                            entry.mask=result==null?new byte[0]:result;
                            if(entry.mask.length==0)entry.failedAtNs=clock.getAsLong();
                        }
                        busy=false;
                    }
                }
            },"bo-name-raster");
            worker.setDaemon(true);
            worker.start();
        }catch(RuntimeException unavailable){
            entry.mask=new byte[0];
            entry.failedAtNs=clock.getAsLong();
            busy=false;
        }
        return new byte[0];
    }
}
