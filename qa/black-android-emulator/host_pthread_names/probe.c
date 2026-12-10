#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { N=3, K=4, READS=5, NAME_CAP=16, SYNC=4 };
static const char *const names[N][K]={
    {"blk-base-a","blk-remote-a","blk-main-a","blk-self-a"},
    {"blk-base-b","blk-remote-b","blk-main-b","blk-self-b"},
    {"blk-base-c","blk-remote-c","blk-main-c","blk-self-c"}
};
static const unsigned main_order[READS]={0,0,1,3,2},worker_order[READS]={0,0,1,2,3};
typedef struct {
    unsigned phase,rows[READS],sets,waits,serial,identity,error;
    pthread_t parent;
    pthread_barrier_t barrier;
} Work;
static unsigned code(unsigned g,unsigned k){return 1+g*K+k;}
static unsigned read_name(pthread_t t,unsigned g,unsigned k){
    char buf[NAME_CAP]={0};
    if(pthread_getname_np(t,buf,sizeof buf)!=0||strcmp(buf,names[g][k]))return 0;
    return code(g,k);
}
static int rendezvous(pthread_barrier_t *b,unsigned *count,unsigned *serial){
    int rc=pthread_barrier_wait(b);
    if(rc!=0&&rc!=PTHREAD_BARRIER_SERIAL_THREAD)return 0;
    (*count)++;*serial+=(rc==PTHREAD_BARRIER_SERIAL_THREAD);
    return 1;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static void rows(const unsigned *v,const unsigned *order){
    printf("[");for(unsigned g=0;g<N;g++){
        unsigned tmp[READS];for(unsigned i=0;i<READS;i++)tmp[i]=v?v[g*READS+i]:code(g,order[i]);
        if(g)printf(",");
        vec(tmp,READS);
    }printf("]");
}
static int fixture(void){
    unsigned assertions=0,unique=0,max_len=0,readbacks=0;
    int valid=1;
    for(unsigned g=0;g<N;g++)for(unsigned k=0;k<K;k++){
        size_t len=strlen(names[g][k]);if(!len||len>=NAME_CAP)valid=0;
        if(len>max_len)max_len=(unsigned)len;
        for(unsigned h=0;h<=g;h++)for(unsigned j=0;j<K;j++){
            if(h==g&&j>=k)break;
            if(strcmp(names[h][j],names[g][k])==0)valid=0;
        }
        unique++;
    }
    for(unsigned g=0;g<N;g++)for(unsigned i=0;i<READS;i++){
        if(main_order[i]>=K||worker_order[i]>=K)valid=0;
        readbacks+=2;
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(N==3);CHECK(K==4);CHECK(valid);CHECK(unique==12);CHECK(max_len==12);
    CHECK(readbacks==30);CHECK(N*SYNC*2==24);CHECK(N*SYNC==12);CHECK(N*4+1==13);
    CHECK(main_order[3]==3&&worker_order[4]==3);CHECK(main_order[4]==2&&worker_order[3]==2);CHECK(code(2,3)==12);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadNamesExecuted\":false,\"expectedMainRows\":",assertions);
    rows(NULL,main_order);printf(",\"expectedWorkerRows\":");rows(NULL,worker_order);
    printf(",\"expectedUniqueNames\":12,\"expectedMaxNameBytes\":12,\"expectedCreates\":3,\"expectedJoins\":3,\"expectedNameSets\":13,\"expectedMainReadbacks\":15,\"expectedWorkerReadbacks\":15,\"expectedRestoreReadbacks\":1,\"expectedBarrierWaits\":24,\"expectedSerialReturns\":12,\"expectedBarrierDestroys\":3,\"expectedIdentityChecks\":3}\n");
    return 0;
}
static void *worker(void *arg){
    Work *w=arg;unsigned g=w->phase;pthread_t self=pthread_self();
    w->identity=!pthread_equal(self,w->parent);
    w->rows[0]=read_name(self,g,0);
    w->rows[1]=read_name(w->parent,g,0);
    if(!rendezvous(&w->barrier,&w->waits,&w->serial))w->error=1;
    if(!rendezvous(&w->barrier,&w->waits,&w->serial))w->error=1;
    w->rows[2]=read_name(self,g,1);
    w->rows[3]=read_name(w->parent,g,2);
    if(pthread_setname_np(self,names[g][3])==0)w->sets++;else w->error=1;
    w->rows[4]=read_name(self,g,3);
    if(!rendezvous(&w->barrier,&w->waits,&w->serial))w->error=1;
    if(!rendezvous(&w->barrier,&w->waits,&w->serial))w->error=1;
    return w;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostPthreadNamesVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_names_blocked\"}\n",s);
    return 1;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return fixture();
    if(argc!=1)return 2;
#if !defined(__linux__) || !defined(__GLIBC__) || !defined(__x86_64__)
    return fail("host_abi");
#endif
    struct utsname u;const char *run=getenv("GITHUB_RUN_ID"),*revision=getenv("GITHUB_SHA");
    if(uname(&u)!=0||strcmp(u.machine,"x86_64")||geteuid()==0||!valid_env(run,0)||!valid_env(revision,1))return fail("host_scope");
    pthread_t self=pthread_self();char original[NAME_CAP]={0},restored[NAME_CAP]={0};
    if(pthread_getname_np(self,original,sizeof original)!=0)return fail("baseline");
    unsigned mr[N*READS]={0},wr[N*READS]={0},creates=0,joins=0,sets=0,waits=0,serial=0,destroys=0,identity=0,main_reads=0,worker_reads=0;
    const char *failure=NULL;
    for(unsigned g=0;g<N;g++){
        Work w={0};w.phase=g;w.parent=self;
        if(pthread_setname_np(self,names[g][0])!=0){failure="parent_base";break;}sets++;
        unsigned *m=&mr[g*READS];m[0]=read_name(self,g,0);
        if(!m[0]){failure="parent_base_read";break;}
        if(pthread_barrier_init(&w.barrier,NULL,2)!=0){failure="barrier_init";break;}
        pthread_t t;void *ret=NULL;
        if(pthread_create(&t,NULL,worker,&w)!=0){
            (void)pthread_barrier_destroy(&w.barrier);failure="create";break;
        }
        creates++;unsigned error=0;
        if(!rendezvous(&w.barrier,&waits,&serial))error=1;
        m[1]=read_name(t,g,0);
        if(pthread_setname_np(t,names[g][1])==0)sets++;else error=1;
        m[2]=read_name(t,g,1);
        if(pthread_setname_np(self,names[g][2])==0)sets++;else error=1;
        if(!rendezvous(&w.barrier,&waits,&serial))error=1;
        if(!rendezvous(&w.barrier,&waits,&serial))error=1;
        m[3]=read_name(t,g,3);m[4]=read_name(self,g,2);
        if(!rendezvous(&w.barrier,&waits,&serial))error=1;
        if(pthread_join(t,&ret)!=0)return fail("join");
        joins++;
        if(pthread_barrier_destroy(&w.barrier)!=0){failure="barrier_destroy";break;}destroys++;
        if(error||w.error||!w.identity||ret!=&w||w.sets!=1||w.waits!=SYNC){failure="worker_result";break;}
        sets+=w.sets;waits+=w.waits;serial+=w.serial;identity+=w.identity;
        for(unsigned i=0;i<READS;i++){
            if(m[i]!=code(g,main_order[i])||w.rows[i]!=code(g,worker_order[i])){failure="name_oracle";break;}
            wr[g*READS+i]=w.rows[i];main_reads++;worker_reads++;
        }
        if(failure)break;
    }
    if(pthread_setname_np(self,original)!=0)return fail("restore_set");
    sets++;
    if(pthread_getname_np(self,restored,sizeof restored)!=0||strcmp(original,restored)!=0)return fail("restore_readback");
    if(failure)return fail(failure);
    if(creates!=3||joins!=3||sets!=13||waits!=24||serial!=12||destroys!=3||identity!=3||main_reads!=15||worker_reads!=15)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_names\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,revision);
    printf("\"observedMainRows\":");rows(mr,main_order);printf(",\n\"observedWorkerRows\":");rows(wr,worker_order);printf(",\n");
    printf("\"uniqueNames\":12,\"maxNameBytes\":12,\"creates\":%u,\"joins\":%u,\"nameSets\":%u,\"mainReadbacks\":%u,\"workerReadbacks\":%u,\"restoreReadbacks\":1,\"barrierWaits\":%u,\"serialReturns\":%u,\"barrierDestroys\":%u,\"identityChecks\":%u,\n",creates,joins,sets,main_reads,worker_reads,waits,serial,destroys,identity);
    printf("\"hostPthreadNamesVerified\":true,\"inheritedNameVerified\":true,\"crossThreadNameSetVerified\":true,\"selfNameSetVerified\":true,\"nameIsolationVerified\":true,\"originalParentNameRestored\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadNamesExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"overlongNamesTested\":false,\"concurrentNameWritesTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"originalParentNameRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pthread_names_oracle_pass\"\n}\n");
    return 0;
}
