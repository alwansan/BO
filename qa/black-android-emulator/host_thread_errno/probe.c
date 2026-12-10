#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=3, SAMPLES=2 };
static const int errors[3]={0,EDOM,ERANGE};
static const int bases[3]={10,16,8};
static const long magnitudes[3]={42,255,63};
static const char *const samples[3][2]={{"+42","-42"},{"+0xff","-0xff"},{"+077","-077"}};
struct role {
    int index;
    pthread_t self;
    int code_rows[PHASES],base_rows[PHASES];
    long values[PHASES*SAMPLES];
    int saves,sets,barrier_checks,parse_checks,conversions,end_checks,restores,restore_checks,waits,serial,identities;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_thread_errno_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int sentinel(int role,int phase){return (2*role+phase)%3;}
static int selection(int role,int phase){return (role+phase)%3;}
static void rendezvous(struct role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct role *p,const pthread_t *ids){
    p->self=pthread_self();
    int original=errno;++p->saves;
    for(int g=0;g<PHASES;++g){
        int s=sentinel(p->index,g),b=selection(p->index,g);
        errno=errors[s];++p->sets;
        rendezvous(p);
        ck(errno==errors[s],"post_barrier_errno");++p->barrier_checks;
        p->code_rows[g]=s;p->base_rows[g]=bases[b];
        for(int j=0;j<SAMPLES;++j){
            char *end=NULL;
            long value=strtol(samples[b][j],&end,bases[b]);
            int observed_errno=errno;++p->conversions;
            ck(observed_errno==errors[s],"valid_conversion_errno");++p->parse_checks;
            ck(end!=NULL&&end==samples[b][j]+strlen(samples[b][j])&&*end=='\0',"complete_conversion");++p->end_checks;
            ck(value==(j==0?magnitudes[b]:-magnitudes[b]),"exact_value");
            p->values[g*SAMPLES+j]=value;
        }
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
    }
    errno=original;++p->restores;
    ck(errno==original,"restore_readback");++p->restore_checks;
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(sentinel(0,0)==0&&sentinel(1,0)==2&&sentinel(2,0)==1);
    REF(sentinel(0,1)==1&&sentinel(1,1)==0&&sentinel(2,1)==2);
    REF(sentinel(0,2)==2&&sentinel(1,2)==1&&sentinel(2,2)==0);
    REF(selection(0,0)==0&&selection(1,0)==1&&selection(2,0)==2);
    REF(selection(0,1)==1&&selection(1,1)==2&&selection(2,1)==0);
    REF(selection(0,2)==2&&selection(1,2)==0&&selection(2,2)==1);
    REF(errors[0]==0&&errors[1]!=0&&errors[2]!=0&&errors[1]!=errors[2]);
    REF(bases[0]==10&&bases[1]==16&&bases[2]==8);
    REF(magnitudes[0]==4*10+2&&magnitudes[1]==15*16+15&&magnitudes[2]==7*8+7);
    REF(ROLES*PHASES==9);
    REF(ROLES*PHASES*SAMPLES==18);
    REF(ROLES*PHASES*2==18);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostThreadErrnoExecuted\":false,\"expectedErrnoRows\":[[0,1,2],[2,0,1],[1,2,0]],\"expectedBaseRows\":[[10,16,8],[16,8,10],[8,10,16]],\"expectedValues\":[[42,-42,255,-255,63,-63],[255,-255,63,-63,42,-42],[63,-63,42,-42,255,-255]],\"expectedCreates\":2,\"expectedJoins\":2,\"expectedSaves\":3,\"expectedSets\":9,\"expectedBarrierChecks\":9,\"expectedParseChecks\":18,\"expectedConversions\":18,\"expectedEndChecks\":18,\"expectedRestores\":3,\"expectedRestoreChecks\":3,\"expectedWaits\":18,\"expectedSerialReturns\":6,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}\n",n);
    return 0;
}
static void print_int_rows(const char *name,int base_rows){
    printf("\"%s\":[",name);
    for(int i=0;i<ROLES;++i){
        int *row=base_rows?roles[i].base_rows:roles[i].code_rows;
        printf("%s[%d,%d,%d]",i?",":"",row[0],row[1],row[2]);
    }
    puts("],");
}
static void print_values(void){
    printf("\"observedValues\":[");
    for(int i=0;i<ROLES;++i){
        long *v=roles[i].values;
        printf("%s[%ld,%ld,%ld,%ld,%ld,%ld]",i?",":"",v[0],v[1],v[2],v[3],v[4],v[5]);
    }
    puts("],");
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,destroys=0;
    for(int i=0;i<ROLES;++i)roles[i].index=i;
    pthread_t ids[ROLES-1];
    for(int i=0;i<ROLES-1;++i){ck(pthread_create(&ids[i],NULL,worker,&roles[i+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int i=0;i<ROLES-1;++i){void *ret=NULL;ck(pthread_join(ids[i],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    int saves=0,sets=0,barrier_checks=0,parse_checks=0,conversions=0,end_checks=0,restores=0,restore_checks=0,waits=0,serial=0,identities=0;
    for(int i=0;i<ROLES;++i){
        struct role *p=&roles[i];
        saves+=p->saves;sets+=p->sets;barrier_checks+=p->barrier_checks;parse_checks+=p->parse_checks;conversions+=p->conversions;end_checks+=p->end_checks;
        restores+=p->restores;restore_checks+=p->restore_checks;waits+=p->waits;serial+=p->serial;identities+=p->identities;
        for(int g=0;g<PHASES;++g){
            int b=selection(i,g);
            ck(p->code_rows[g]==sentinel(i,g)&&p->base_rows[g]==bases[b],"rows");
            ck(p->values[g*2]==magnitudes[b]&&p->values[g*2+1]==-magnitudes[b],"value_rows");
        }
    }
    ck(creates==2&&joins==2&&destroys==1&&identities==2,"lifecycle_counts");
    ck(saves==3&&sets==9&&barrier_checks==9&&parse_checks==18&&conversions==18&&end_checks==18&&restores==3&&restore_checks==3&&waits==18&&serial==6,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_errno\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_int_rows("observedErrnoRows",0);
    print_int_rows("observedBaseRows",1);
    print_values();
    printf("\"creates\":%d,\"joins\":%d,\"saves\":%d,\"sets\":%d,\"barrierChecks\":%d,\"parseChecks\":%d,\"conversions\":%d,\"endChecks\":%d,\"restores\":%d,\"restoreChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,saves,sets,barrier_checks,parse_checks,conversions,end_checks,restores,restore_checks,waits,serial,identities,destroys);
    puts("\"hostThreadErrnoVerified\":true,\"threadErrnoIsolationVerified\":true,\"validConversionsVerified\":true,\"successfulConversionErrnoPreservationVerified\":true,\"originalErrnoRestored\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidThreadErrnoExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"overflowTested\":false,\"invalidConversionTested\":false,\"systemCallFailureTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\"originalErrnoRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_errno_oracle_pass\"\n}");
    return 0;
}
