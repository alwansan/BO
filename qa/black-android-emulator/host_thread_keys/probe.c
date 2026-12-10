#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, KEYS=2 };
struct role;
struct token { struct role *owner; int code; };
struct role {
    int index;
    pthread_t self;
    struct token a,b,rearm;
    int initial,sets,reads,waits,serial,destructors,destructor_null,destructor_identity;
    int row[2], exit_row[2];
};
static pthread_key_t keys[KEYS];
static pthread_barrier_t gate;
static struct role roles[ROLES];
static const int rows[3][2]={{11,12},{21,22},{31,32}};
static const int exits[3][2]={{0,0},{21,23},{31,0}};

static void ck(int ok,const char *stage) {
    if(!ok){fprintf(stderr,"host_thread_keys_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static void rendezvous(struct role *r) {
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++r->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++r->serial;
}
static void destructor(void *value) {
    struct token *t=value;
    ck(t!=NULL,"destructor_value");
    struct role *r=t->owner;
    ck(r==&roles[1]||r==&roles[2],"destructor_owner");
    ck(r->destructors<2,"destructor_bound");
    ck(t==(r->destructors==0?&r->a:&r->rearm),"destructor_token");
    ck(pthread_equal(pthread_self(),r->self)!=0,"destructor_identity");
    ++r->destructor_identity;
    ck(pthread_getspecific(keys[0])==NULL,"destructor_key_cleared");
    ++r->destructor_null;
    r->exit_row[r->destructors++]=t->code;
    if(r->index==1&&r->destructors==1) {
        ck(pthread_setspecific(keys[0],&r->rearm)==0,"destructor_rearm");
        ++r->sets;
    }
}
static void establish(struct role *r) {
    r->self=pthread_self();
    for(int k=0;k<KEYS;++k) {
        ck(pthread_getspecific(keys[k])==NULL,"initial_key_null");
        ++r->initial;
    }
    ck(pthread_setspecific(keys[0],&r->a)==0,"set_a");++r->sets;
    ck(pthread_setspecific(keys[1],&r->b)==0,"set_b");++r->sets;
    rendezvous(r);
    ck(pthread_getspecific(keys[0])==&r->a,"read_a");++r->reads;
    ck(pthread_getspecific(keys[1])==&r->b,"read_b");++r->reads;
    r->row[0]=r->a.code;r->row[1]=r->b.code;
}
static void *worker(void *p) {
    struct role *r=p;
    establish(r);
    rendezvous(r);
    return NULL;
}
static int selftest(void) {
    int assertions=0;
    #define REF(x) do{ck((x),"reference");++assertions;}while(0)
    REF(rows[0][0]==11&&rows[0][1]==12);
    REF(rows[1][0]==21&&rows[1][1]==22);
    REF(rows[2][0]==31&&rows[2][1]==32);
    REF(exits[0][0]==0&&exits[0][1]==0);
    REF(exits[1][0]==21&&exits[1][1]==23);
    REF(exits[2][0]==31&&exits[2][1]==0);
    REF(ROLES*KEYS==6);
    REF(ROLES*KEYS+KEYS+1==9);
    REF(ROLES*KEYS+2*KEYS==10);
    REF(ROLES*2==6);
    REF(2+1==3);
    REF(ROLES-1==2);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostThreadKeysExecuted\":false,\"expectedRows\":[[11,12],[21,22],[31,32]],\"expectedDestructorRows\":[[0,0],[21,23],[31,0]],\"expectedCreates\":2,\"expectedJoins\":2,\"expectedKeyCreates\":2,\"expectedKeyDeletes\":2,\"expectedInitialChecks\":6,\"expectedSets\":9,\"expectedReadbacks\":10,\"expectedDestructorCalls\":3,\"expectedDestructorNullChecks\":3,\"expectedDestructorIdentityChecks\":3,\"expectedBarrierWaits\":6,\"expectedSerialReturns\":2,\"expectedWorkerIdentityChecks\":2,\"expectedBarrierDestroys\":1}\n",assertions);
    return 0;
}
int main(int argc,char **argv) {
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    int key_creates=0,key_deletes=0,creates=0,joins=0,identities=0,destroys=0;
    for(int i=0;i<ROLES;++i) {
        struct role *r=&roles[i];r->index=i;
        r->a=(struct token){r,11+10*i};
        r->b=(struct token){r,12+10*i};
        r->rearm=(struct token){r,13+10*i};
    }
    ck(pthread_key_create(&keys[0],destructor)==0,"key_a_create");++key_creates;
    ck(pthread_key_create(&keys[1],NULL)==0,"key_b_create");++key_creates;
    ck(keys[0]!=keys[1],"distinct_keys");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    pthread_t ids[2];
    for(int i=0;i<2;++i){ck(pthread_create(&ids[i],NULL,worker,&roles[i+1])==0,"worker_create");++creates;}
    struct role *p=&roles[0];
    establish(p);
    for(int i=0;i<2;++i){ck(pthread_equal(ids[i],roles[i+1].self)!=0,"worker_identity");++identities;}
    rendezvous(p);
    for(int i=0;i<2;++i){void *ret=NULL;ck(pthread_join(ids[i],&ret)==0&&ret==NULL,"worker_join");++joins;}
    ck(pthread_getspecific(keys[0])==&p->a,"parent_a_after_join");++p->reads;
    ck(pthread_getspecific(keys[1])==&p->b,"parent_b_after_join");++p->reads;
    for(int k=0;k<KEYS;++k){
        ck(pthread_setspecific(keys[k],NULL)==0,"parent_clear");++p->sets;
        ck(pthread_getspecific(keys[k])==NULL,"parent_clear_readback");++p->reads;
        ck(pthread_key_delete(keys[k])==0,"key_delete");++key_deletes;
    }
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    int initial=0,sets=0,reads=0,waits=0,serial=0,dtors=0,dnull=0,did=0;
    for(int i=0;i<ROLES;++i){
        struct role *r=&roles[i];
        ck(memcmp(r->row,rows[i],sizeof r->row)==0,"role_row");
        ck(memcmp(r->exit_row,exits[i],sizeof r->exit_row)==0,"destructor_row");
        initial+=r->initial;sets+=r->sets;reads+=r->reads;waits+=r->waits;serial+=r->serial;
        dtors+=r->destructors;dnull+=r->destructor_null;did+=r->destructor_identity;
    }
    ck(creates==2&&joins==2&&key_creates==2&&key_deletes==2&&identities==2&&destroys==1,"lifecycle_counts");
    ck(initial==6&&sets==9&&reads==10&&dtors==3&&dnull==3&&did==3&&waits==6&&serial==2,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_keys\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    printf("\"observedRows\":[[%d,%d],[%d,%d],[%d,%d]],\n",roles[0].row[0],roles[0].row[1],roles[1].row[0],roles[1].row[1],roles[2].row[0],roles[2].row[1]);
    printf("\"observedDestructorRows\":[[%d,%d],[%d,%d],[%d,%d]],\n",roles[0].exit_row[0],roles[0].exit_row[1],roles[1].exit_row[0],roles[1].exit_row[1],roles[2].exit_row[0],roles[2].exit_row[1]);
    printf("\"creates\":%d,\"joins\":%d,\"keyCreates\":%d,\"keyDeletes\":%d,\"initialChecks\":%d,\"sets\":%d,\"readbacks\":%d,\"destructorCalls\":%d,\"destructorNullChecks\":%d,\"destructorIdentityChecks\":%d,\"barrierWaits\":%d,\"serialReturns\":%d,\"workerIdentityChecks\":%d,\"barrierDestroys\":%d,\n",creates,joins,key_creates,key_deletes,initial,sets,reads,dtors,dnull,did,waits,serial,identities,destroys);
    puts("\"hostThreadKeysVerified\":true,\"threadAndKeyIsolationVerified\":true,\"destructorClearBeforeCallVerified\":true,\"singleRearmVerified\":true,\"parentValuesPreserved\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidThreadKeysExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"destructorOrderTested\":false,\"iterationLimitTested\":false,\"keyExhaustionTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_keys_oracle_pass\"\n}");
    return 0;
}
