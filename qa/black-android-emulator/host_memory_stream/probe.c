#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, PREFIX=4, TOTAL=7 };
struct role {
    int index;
    pthread_t self;
    unsigned char prefix_rows[PHASES][PREFIX],read_rows[PHASES][TOTAL];
    int writers,readers,writes,written,flushes,seeks,positions,reads,read_bytes;
    int snapshots,terminators,guards,eof_checks,eof_clears,closes,frees,waits,serial,identities;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_memory_stream_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static void fixture(int role,int phase,unsigned char prefix[PREFIX],unsigned char full[TOTAL]){
    unsigned char b=(unsigned char)(16*(role+1)+8*phase);
    prefix[0]=b+1;prefix[1]=b+2;prefix[2]=0;prefix[3]=b+3;
    memcpy(full,prefix,PREFIX);full[1]=b+4;
    full[4]=b+5;full[5]=0;full[6]=b+6;
}
static void rendezvous(struct role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void write_bytes(struct role *p,FILE *f,const unsigned char *data,size_t count){
    ck(fwrite(data,1,count,f)==count,"write");++p->writes;p->written+=(int)count;
}
static void read_bytes(struct role *p,FILE *f,unsigned char *data,size_t count){
    ck(fread(data,1,count,f)==count,"read");++p->reads;p->read_bytes+=(int)count;
}
static void seek_to(struct role *p,FILE *f,long offset){
    ck(fseek(f,offset,SEEK_SET)==0,"seek");++p->seeks;
}
static void position(struct role *p,FILE *f,long offset){
    ck(ftell(f)==offset,"position");++p->positions;
}
static void flush(struct role *p,FILE *f){
    ck(fflush(f)==0,"flush");++p->flushes;
}
static void snapshot(struct role *p,const char *mem,size_t len,const unsigned char *want,size_t n){
    ck(mem!=NULL&&len==n&&memcmp(mem,want,n)==0,"snapshot");++p->snapshots;
    ck(mem[n]=='\0',"terminator");++p->terminators;
}
static void close_stream(struct role *p,FILE *f){
    ck(fclose(f)==0,"close");++p->closes;
}
static void run_role(struct role *p,const pthread_t *ids){
    p->self=pthread_self();
    for(int g=0;g<PHASES;++g){
        unsigned char prefix[PREFIX],full[TOTAL];
        fixture(p->index,g,prefix,full);
        char *mem=NULL;
        size_t size=0;
        FILE *w=open_memstream(&mem,&size);
        ck(w!=NULL,"writer_open");++p->writers;
        write_bytes(p,w,prefix,PREFIX);
        flush(p,w);
        position(p,w,PREFIX);
        snapshot(p,mem,size,prefix,PREFIX);
        memcpy(p->prefix_rows[g],mem,PREFIX);
        rendezvous(p);
        snapshot(p,mem,size,prefix,PREFIX);
        seek_to(p,w,1);position(p,w,1);
        write_bytes(p,w,full+1,1);position(p,w,2);
        seek_to(p,w,PREFIX);position(p,w,PREFIX);
        write_bytes(p,w,full+PREFIX,TOTAL-PREFIX);
        flush(p,w);position(p,w,TOTAL);
        snapshot(p,mem,size,full,TOTAL);
        close_stream(p,w);
        snapshot(p,mem,size,full,TOTAL);
        FILE *r=fmemopen(mem,size,"r");
        ck(r!=NULL,"reader_open");++p->readers;
        unsigned char got[TOTAL+1],again[4];
        memset(got,0x7e,sizeof got);memset(again,0x7e,sizeof again);
        read_bytes(p,r,got,2);position(p,r,2);
        read_bytes(p,r,got+2,TOTAL-2);position(p,r,TOTAL);
        ck(memcmp(got,full,TOTAL)==0,"full_readback");++p->snapshots;
        ck(got[TOTAL]==0x7e,"full_guard");++p->guards;
        memcpy(p->read_rows[g],got,TOTAL);
        ck(fgetc(r)==EOF&&feof(r)&&!ferror(r),"normal_eof");++p->eof_checks;
        seek_to(p,r,1);position(p,r,1);
        ck(!feof(r)&&!ferror(r),"seek_clears_eof");++p->eof_clears;
        read_bytes(p,r,again,3);position(p,r,4);
        ck(memcmp(again,full+1,3)==0,"seek_readback");++p->snapshots;
        ck(again[3]==0x7e,"seek_guard");++p->guards;
        close_stream(p,r);
        free(mem);++p->frees;
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(const char *name,int observed,int final){
    printf("\"%s\":[",name);
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g){
            unsigned char prefix[PREFIX],full[TOTAL];
            fixture(r,g,prefix,full);
            const unsigned char *row=observed?(final?roles[r].read_rows[g]:roles[r].prefix_rows[g]):(final?full:prefix);
            printf("%s[",g?",":"");
            for(int k=0;k<(final?TOTAL:PREFIX);++k)printf("%s%u",k?",":"",(unsigned)row[k]);
            printf("]");
        }
        printf("]");
    }
    printf("],");
}
static int selftest(void){
    int n=0;
    unsigned char prefix[PREFIX],full[TOTAL];
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    fixture(0,0,prefix,full);
    REF(prefix[0]==17&&prefix[1]==18&&prefix[2]==0&&prefix[3]==19);
    REF(full[1]==20&&full[4]==21&&full[5]==0&&full[6]==22);
    fixture(2,1,prefix,full);
    REF(prefix[0]==57&&prefix[1]==58&&prefix[2]==0&&prefix[3]==59);
    REF(full[1]==60&&full[4]==61&&full[5]==0&&full[6]==62);
    REF(ROLES*PHASES==6);
    REF(ROLES*PHASES*3==18);
    REF(ROLES*PHASES*(PREFIX+1+TOTAL-PREFIX)==48);
    REF(ROLES*PHASES*(TOTAL+3)==60);
    REF(ROLES*PHASES*9==54);
    REF(ROLES*PHASES*6==36);
    REF(ROLES*PHASES*4==24);
    REF(ROLES*PHASES*2==12);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostMemoryStreamExecuted\":false,",n);
    print_rows("expectedPrefixRows",0,0);print_rows("expectedReadRows",0,1);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedWriters\":6,\"expectedReaders\":6,\"expectedWrites\":18,\"expectedWritten\":48,\"expectedFlushes\":12,\"expectedSeeks\":18,\"expectedPositions\":54,\"expectedReads\":18,\"expectedReadBytes\":60,\"expectedSnapshots\":36,\"expectedTerminators\":24,\"expectedGuards\":12,\"expectedEofChecks\":6,\"expectedEofClears\":6,\"expectedCloses\":12,\"expectedFrees\":6,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,destroys=0;
    pthread_t ids[ROLES-1];
    for(int i=0;i<ROLES;++i)roles[i].index=i;
    for(int i=0;i<ROLES-1;++i){ck(pthread_create(&ids[i],NULL,worker,&roles[i+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int i=0;i<ROLES-1;++i){void *ret=NULL;ck(pthread_join(ids[i],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    struct role totals={0};
    for(int i=0;i<ROLES;++i){
        struct role *p=&roles[i];
        #define SUM(k) totals.k+=p->k
        SUM(writers);SUM(readers);SUM(writes);SUM(written);SUM(flushes);SUM(seeks);SUM(positions);SUM(reads);SUM(read_bytes);
        SUM(snapshots);SUM(terminators);SUM(guards);SUM(eof_checks);SUM(eof_clears);SUM(closes);SUM(frees);SUM(waits);SUM(serial);SUM(identities);
        #undef SUM
    }
    struct role *t=&totals;
    ck(creates==2&&joins==2&&destroys==1&&t->identities==2,"lifecycle_counts");
    ck(t->writers==6&&t->readers==6&&t->writes==18&&t->written==48&&t->flushes==12&&t->seeks==18&&t->positions==54&&t->reads==18&&t->read_bytes==60,"stream_counts");
    ck(t->snapshots==36&&t->terminators==24&&t->guards==12&&t->eof_checks==6&&t->eof_clears==6&&t->closes==12&&t->frees==6&&t->waits==12&&t->serial==4,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_memory_stream\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_rows("observedPrefixRows",1,0);putchar('\n');
    print_rows("observedReadRows",1,1);putchar('\n');
    printf("\"creates\":%d,\"joins\":%d,\"writers\":%d,\"readers\":%d,\"writes\":%d,\"written\":%d,\"flushes\":%d,\"seeks\":%d,\"positions\":%d,\"reads\":%d,\"readBytes\":%d,\n",creates,joins,t->writers,t->readers,t->writes,t->written,t->flushes,t->seeks,t->positions,t->reads,t->read_bytes);
    printf("\"snapshots\":%d,\"terminators\":%d,\"guards\":%d,\"eofChecks\":%d,\"eofClears\":%d,\"closes\":%d,\"frees\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",t->snapshots,t->terminators,t->guards,t->eof_checks,t->eof_clears,t->closes,t->frees,t->waits,t->serial,t->identities,destroys);
    puts("\"hostMemoryStreamVerified\":true,\"ownedStreamIsolationVerified\":true,\"flushPublicationVerified\":true,\"seekOverwriteAppendVerified\":true,\"embeddedNulReadbackVerified\":true,\"normalEofAndSeekRecoveryVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidMemoryStreamExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"fileBackedStreamUsed\":false,\"allocationGrowthVerified\":false,\"sharedStreamMutationTested\":false,\"invalidArgumentsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_memory_stream_oracle_pass\"\n}");
    return 0;
}
