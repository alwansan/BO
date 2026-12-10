#define _GNU_SOURCE
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=3, PAIR=2, FIELDS=9, FIXTURES=6 };
struct fixture { int64_t epoch; int fields[FIELDS]; };
static const struct fixture fixtures[FIXTURES]={
    {INT64_C(-2),{1969,12,31,23,59,58,3,364,0}},
    {INT64_C(0),{1970,1,1,0,0,0,4,0,0}},
    {INT64_C(951827696),{2000,2,29,12,34,56,2,59,0}},
    {INT64_C(1709251199),{2024,2,29,23,59,59,4,59,0}},
    {INT64_C(2147483648),{2038,1,19,3,14,8,2,18,0}},
    {INT64_C(4107542400),{2100,3,1,0,0,0,1,59,0}}
};
struct role {
    int index;
    pthread_t self;
    int indices[PHASES*PAIR],values[PHASES*PAIR][FIELDS];
    int64_t epochs[PHASES*PAIR];
    int conversions,roundtrips,field_checks,preservation_checks,waits,serial,identities;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_thread_utc_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int selection(int r,int g,int j){return j==0?(r+g)%3:3+(2*r+g)%3;}
static void unpack(const struct tm *t,int out[FIELDS]){
    out[0]=t->tm_year+1900;out[1]=t->tm_mon+1;out[2]=t->tm_mday;
    out[3]=t->tm_hour;out[4]=t->tm_min;out[5]=t->tm_sec;
    out[6]=t->tm_wday;out[7]=t->tm_yday;out[8]=t->tm_isdst;
}
static void rendezvous(struct role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct role *p,const pthread_t *ids){
    p->self=pthread_self();
    for(int g=0;g<PHASES;++g){
        struct tm out[PAIR]={{0},{0}};
        int ref[PAIR];
        for(int j=0;j<PAIR;++j){
            int i=selection(p->index,g,j);
            ref[j]=i;p->indices[g*PAIR+j]=i;
            time_t t=(time_t)fixtures[i].epoch;
            ck((int64_t)t==fixtures[i].epoch,"representable_epoch");
            ck(gmtime_r(&t,&out[j])==&out[j],"caller_storage");++p->conversions;
            unpack(&out[j],p->values[g*PAIR+j]);
            ck(memcmp(p->values[g*PAIR+j],fixtures[i].fields,sizeof fixtures[i].fields)==0,"civil_fields");
            p->field_checks+=FIELDS;
        }
        rendezvous(p);
        for(int j=0;j<PAIR;++j){
            int snapshot[FIELDS];
            unpack(&out[j],snapshot);
            ck(memcmp(snapshot,p->values[g*PAIR+j],sizeof snapshot)==0,"independent_storage");++p->preservation_checks;
            struct tm copy=out[j];
            time_t t=timegm(&copy);
            ck((int64_t)t==fixtures[ref[j]].epoch,"utc_roundtrip");++p->roundtrips;
            p->epochs[g*PAIR+j]=(int64_t)t;
        }
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed){
    printf("\"%sFixtureRows\":[",observed?"observed":"expected");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g)for(int j=0;j<PAIR;++j){
            int k=g*PAIR+j;
            printf("%s%d",k?",":"",observed?roles[r].indices[k]:selection(r,g,j));
        }
        printf("]");
    }
    printf("],");
    printf("\"%sEpochRows\":[",observed?"observed":"expected");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g)for(int j=0;j<PAIR;++j){
            int k=g*PAIR+j;
            int64_t v=observed?roles[r].epochs[k]:fixtures[selection(r,g,j)].epoch;
            printf("%s%" PRId64,k?",":"",v);
        }
        printf("]");
    }
    printf("],");
    printf("\"%sCivilRows\":[",observed?"observed":"expected");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g)for(int j=0;j<PAIR;++j){
            int k=g*PAIR+j;
            const int *f=observed?roles[r].values[k]:fixtures[selection(r,g,j)].fields;
            printf("%s[",k?",":"");
            for(int z=0;z<FIELDS;++z)printf("%s%d",z?",":"",f[z]);
            printf("]");
        }
        printf("]");
    }
    printf("],");
}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(fixtures[0].epoch==-2&&fixtures[0].fields[0]==1969&&fixtures[0].fields[7]==364);
    REF(fixtures[1].epoch==0&&fixtures[1].fields[6]==4&&fixtures[1].fields[7]==0);
    REF(fixtures[2].fields[0]==2000&&fixtures[2].fields[1]==2&&fixtures[2].fields[2]==29);
    REF(fixtures[3].fields[0]==2024&&fixtures[3].fields[1]==2&&fixtures[3].fields[2]==29);
    REF(fixtures[4].epoch==INT64_C(2147483648)&&fixtures[4].fields[0]==2038);
    REF(fixtures[5].fields[0]==2100&&fixtures[5].fields[1]==3&&fixtures[5].fields[2]==1&&fixtures[5].fields[7]==59);
    REF(selection(0,0,0)==0&&selection(0,0,1)==3);
    REF(selection(1,0,0)==1&&selection(1,0,1)==5);
    REF(selection(2,0,0)==2&&selection(2,0,1)==4);
    REF(ROLES*PHASES*PAIR==18);
    REF(ROLES*PHASES*PAIR*FIELDS==162);
    REF(ROLES*PHASES*2==18);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostThreadUtcExecuted\":false,",n);
    print_rows(0);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedConversions\":18,\"expectedRoundtrips\":18,\"expectedFieldChecks\":162,\"expectedPreservationChecks\":18,\"expectedWaits\":18,\"expectedSerialReturns\":6,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&sizeof(time_t)>=8,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,destroys=0;
    pthread_t ids[ROLES-1];
    for(int r=0;r<ROLES;++r)roles[r].index=r;
    for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    int conversions=0,roundtrips=0,field_checks=0,preservation_checks=0,waits=0,serial=0,identities=0;
    for(int r=0;r<ROLES;++r){
        struct role *p=&roles[r];
        conversions+=p->conversions;roundtrips+=p->roundtrips;field_checks+=p->field_checks;preservation_checks+=p->preservation_checks;waits+=p->waits;serial+=p->serial;identities+=p->identities;
    }
    ck(creates==2&&joins==2&&destroys==1&&identities==2,"lifecycle_counts");
    ck(conversions==18&&roundtrips==18&&field_checks==162&&preservation_checks==18&&waits==18&&serial==6,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_utc\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_rows(1);
    printf("\"creates\":%d,\"joins\":%d,\"conversions\":%d,\"roundtrips\":%d,\"fieldChecks\":%d,\"preservationChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,conversions,roundtrips,field_checks,preservation_checks,waits,serial,identities,destroys);
    puts("\"hostThreadUtcVerified\":true,\"callerStorageVerified\":true,\"concurrentStoragePreservationVerified\":true,\"utcRoundtripsVerified\":true,\"leapAndCenturyFixturesVerified\":true,\"post2038FixtureVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidThreadUtcExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"localTimezoneConversionTested\":false,\"timezoneMutationUsed\":false,\"currentClockRead\":false,\"invalidArgumentsTested\":false,\"leapSecondTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_utc_oracle_pass\"\n}");
    return 0;
}
