#define _GNU_SOURCE
#include <pthread.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, WORKERS=2, PHASES=4, SAMPLES=4 };
static const int round_modes[PHASES]={FE_TONEAREST,FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO};
static const int expected_values[PHASES][SAMPLES]={{2,-2,4,-4},{2,-3,3,-4},{3,-2,4,-3},{2,-2,3,-3}};
static volatile double samples[SAMPLES]={2.5,-2.5,3.5,-3.5};
typedef struct {
    pthread_barrier_t *gate;
    pthread_t parent;
    unsigned role,modes[PHASES],flags[PHASES];
    int values[PHASES*SAMPLES];
    unsigned saves,restores,restore_checks,hold_checks,mode_sets,mode_queries,clears,raises,flag_queries,flag_checks,roundings,waits,serial,identity,error;
} Work;
static unsigned mode_for(unsigned r,unsigned g){return (r+g)%PHASES;}
static unsigned flag_for(unsigned r,unsigned g){return (r+g)%2;}
static void uvec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static void ivec(const int *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%d",i?",":"",v[i]);printf("]");
}
static void mode_rows(const unsigned *v,int flag){
    printf("[");for(unsigned r=0;r<ROLES;r++){
        unsigned row[PHASES];
        for(unsigned g=0;g<PHASES;g++)row[g]=v?v[r*PHASES+g]:(flag?flag_for(r,g):mode_for(r,g));
        if(r)printf(",");
        uvec(row,PHASES);
    }printf("]");
}
static void value_rows(const int *v){
    printf("[");for(unsigned r=0;r<ROLES;r++){
        int row[PHASES*SAMPLES];
        for(unsigned g=0;g<PHASES;g++)for(unsigned i=0;i<SAMPLES;i++)
            row[g*SAMPLES+i]=v?v[r*PHASES*SAMPLES+g*SAMPLES+i]:expected_values[mode_for(r,g)][i];
        if(r)printf(",");
        ivec(row,PHASES*SAMPLES);
    }printf("]");
}
static int fixture(void){
    unsigned assertions=0,modes[PHASES]={0},flags=0;
    int ok=1;
    for(unsigned r=0;r<ROLES;r++)for(unsigned g=0;g<PHASES;g++){
        unsigned mode=mode_for(r,g);modes[mode]++;flags+=flag_for(r,g);
        for(unsigned i=0;i<SAMPLES;i++){
            int whole=i<2?2:3,negative=(i%2)!=0;
            int magnitude=whole;
            if(mode==0)magnitude=whole+(whole%2);
            else if((mode==1&&negative)||(mode==2&&!negative))magnitude=whole+1;
            if(expected_values[mode][i]!=(negative?-magnitude:magnitude))ok=0;
        }
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(ROLES==3);CHECK(WORKERS==2);CHECK(PHASES==4);CHECK(SAMPLES==4);
    CHECK(ok);CHECK(modes[0]==3&&modes[1]==3&&modes[2]==3&&modes[3]==3);
    CHECK(flags==6);CHECK(ROLES*PHASES*SAMPLES==48);
    CHECK(ROLES*PHASES==12);CHECK(ROLES*(PHASES+2)==18);
    CHECK(ROLES*(2*PHASES+3)==33);CHECK(ROLES*PHASES*2==24);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostThreadFenvExecuted\":false,\"expectedModeRows\":",assertions);
    mode_rows(NULL,0);printf(",\"expectedFlagRows\":");mode_rows(NULL,1);
    printf(",\"expectedValueRows\":");value_rows(NULL);
    printf(",\"expectedCreates\":2,\"expectedJoins\":2,\"expectedEnvSaves\":3,\"expectedEnvRestores\":3,\"expectedRestoreChecks\":6,\"expectedHoldClearChecks\":3,\"expectedModeSets\":12,\"expectedModeQueries\":18,\"expectedFlagClears\":12,\"expectedFlagRaises\":6,\"expectedFlagQueries\":33,\"expectedPhaseFlagChecks\":24,\"expectedRoundings\":48,\"expectedBarrierWaits\":24,\"expectedSerialReturns\":8,\"expectedWorkerIdentityChecks\":2,\"expectedBarrierDestroys\":1}\n");
    return 0;
}
static int barrier(Work *w){
    int rc=pthread_barrier_wait(w->gate);
    if(rc!=0&&rc!=PTHREAD_BARRIER_SERIAL_THREAD)return 0;
    w->waits++;w->serial+=(rc==PTHREAD_BARRIER_SERIAL_THREAD);return 1;
}
static int query_mode(Work *w){w->mode_queries++;return fegetround();}
static int query_flags(Work *w){w->flag_queries++;return fetestexcept(FE_ALL_EXCEPT);}
static void execute(Work *w){
    int old_mode=query_mode(w),old_flags=query_flags(w);
    fenv_t saved;
    int held=feholdexcept(&saved)==0;
    if(!held)w->error=1;
    else{
        w->saves++;
        if(query_flags(w)!=0)w->error=1;else w->hold_checks++;
    }
    if(old_mode==-1)w->error=1;
    for(unsigned g=0;g<PHASES;g++){
        unsigned mode=mode_for(w->role,g),flag=flag_for(w->role,g);
        int want_flags=flag?FE_INEXACT:0;
        if(held){
            if(fesetround(round_modes[mode])!=0)w->error=1;else w->mode_sets++;
            if(feclearexcept(FE_ALL_EXCEPT)!=0)w->error=1;else w->clears++;
            if(flag){if(feraiseexcept(FE_INEXACT)!=0)w->error=1;else w->raises++;}
        }
        if(!barrier(w))w->error=1;
        if(held){
            if(query_mode(w)!=round_modes[mode])w->error=1;else w->modes[g]=mode;
            int before=query_flags(w);
            if(before!=want_flags)w->error=1;else w->flag_checks++;
            for(unsigned i=0;i<SAMPLES;i++){
                double result=nearbyint(samples[i]);
                if(result!=(double)expected_values[mode][i])w->error=1;
                else{w->values[g*SAMPLES+i]=(int)result;w->roundings++;}
            }
            int after=query_flags(w);
            if(after!=want_flags||after!=before)w->error=1;
            else{w->flag_checks++;w->flags[g]=flag;}
        }
        if(!barrier(w))w->error=1;
    }
    if(held){
        if(fesetenv(&saved)!=0)w->error=1;
        else{
            w->restores++;
            if(query_mode(w)!=old_mode)w->error=1;else w->restore_checks++;
            if(query_flags(w)!=old_flags)w->error=1;else w->restore_checks++;
        }
    }
}
static void *worker(void *arg){
    Work *w=arg;
    w->identity=!pthread_equal(pthread_self(),w->parent);
    if(!w->identity)w->error=1;
    execute(w);return w;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostThreadFenvVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_thread_fenv_blocked\"}\n",s);
    return 1;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return fixture();
    if(argc!=1)return 2;
#if !defined(__linux__) || !defined(__GLIBC__) || !defined(__x86_64__)
    return fail("host_abi");
#endif
    struct utsname u;const char *run=getenv("GITHUB_RUN_ID"),*rev=getenv("GITHUB_SHA");
    if(uname(&u)!=0||strcmp(u.machine,"x86_64")||geteuid()==0||!valid_env(run,0)||!valid_env(rev,1))return fail("host_scope");
    pthread_barrier_t gate;
    if(pthread_barrier_init(&gate,NULL,ROLES)!=0)return fail("barrier_init");
    Work w[ROLES]={0};
    pthread_t parent=pthread_self(),t[WORKERS];
    unsigned creates=0,joins=0;
    for(unsigned r=0;r<ROLES;r++){
        w[r].gate=&gate;w[r].parent=parent;w[r].role=r;
        if(r){
            if(pthread_create(&t[r-1],NULL,worker,&w[r])!=0)return fail("create");
            creates++;
        }
    }
    execute(&w[0]);
    int ok=1;
    for(unsigned r=1;r<ROLES;r++){
        void *ret=NULL;
        if(pthread_join(t[r-1],&ret)!=0)return fail("join");
        joins++;
        if(ret!=&w[r]||w[r].identity!=1)ok=0;
    }
    if(pthread_barrier_destroy(&gate)!=0)return fail("barrier_destroy");
    unsigned modes[ROLES*PHASES]={0},flags[ROLES*PHASES]={0};
    int values[ROLES*PHASES*SAMPLES]={0};
    unsigned saves=0,restores=0,restore_checks=0,hold_checks=0,mode_sets=0,mode_queries=0,clears=0,raises=0,flag_queries=0,flag_checks=0,roundings=0,waits=0,serial=0,ids=0;
    for(unsigned r=0;r<ROLES;r++){
        if(w[r].error||w[r].restores!=1)ok=0;
        for(unsigned g=0;g<PHASES;g++){
            unsigned j=r*PHASES+g;
            modes[j]=w[r].modes[g];flags[j]=w[r].flags[g];
            if(modes[j]!=mode_for(r,g)||flags[j]!=flag_for(r,g))ok=0;
            for(unsigned i=0;i<SAMPLES;i++){
                values[j*SAMPLES+i]=w[r].values[g*SAMPLES+i];
                if(values[j*SAMPLES+i]!=expected_values[mode_for(r,g)][i])ok=0;
            }
        }
        saves+=w[r].saves;restores+=w[r].restores;restore_checks+=w[r].restore_checks;hold_checks+=w[r].hold_checks;
        mode_sets+=w[r].mode_sets;mode_queries+=w[r].mode_queries;clears+=w[r].clears;raises+=w[r].raises;
        flag_queries+=w[r].flag_queries;flag_checks+=w[r].flag_checks;roundings+=w[r].roundings;
        waits+=w[r].waits;serial+=w[r].serial;ids+=w[r].identity;
    }
    if(!ok)return fail("fenv_oracle");
    if(creates!=2||joins!=2||saves!=3||restores!=3||restore_checks!=6||hold_checks!=3||
       mode_sets!=12||mode_queries!=18||clears!=12||raises!=6||flag_queries!=33||flag_checks!=24||
       roundings!=48||waits!=24||serial!=8||ids!=2)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_fenv\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,rev);
    printf("\"observedModeRows\":");mode_rows(modes,0);printf(",\n\"observedFlagRows\":");mode_rows(flags,1);printf(",\n\"observedValueRows\":");value_rows(values);printf(",\n");
    printf("\"creates\":%u,\"joins\":%u,\"envSaves\":%u,\"envRestores\":%u,\"restoreChecks\":%u,\"holdClearChecks\":%u,\"modeSets\":%u,\"modeQueries\":%u,\"flagClears\":%u,\"flagRaises\":%u,\"flagQueries\":%u,\"phaseFlagChecks\":%u,\"roundings\":%u,\"barrierWaits\":%u,\"serialReturns\":%u,\"workerIdentityChecks\":%u,\"barrierDestroys\":1,\n",creates,joins,saves,restores,restore_checks,hold_checks,mode_sets,mode_queries,clears,raises,flag_queries,flag_checks,roundings,waits,serial,ids);
    printf("\"hostThreadFenvVerified\":true,\"threadRoundingIsolationVerified\":true,\"threadFlagIsolationVerified\":true,\"nearbyintValuesVerified\":true,\"nearbyintFlagPreservationVerified\":true,\"originalModeAndFlagsRestored\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidThreadFenvExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"trapDeliveryTested\":false,\"trapMaskReadbackTested\":false,\"nonfiniteInputsTested\":false,\"otherExceptionFlagsRaised\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\"originalEnvironmentRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_fenv_oracle_pass\"\n}\n");
    return 0;
}
