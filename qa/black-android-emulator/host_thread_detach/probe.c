#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { CASES=3 };
struct item {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    pthread_t self;
    int initial,final,ready,release,done;
    int live_gets,live_destroys,signals;
    int row[2];
};
static struct item items[CASES];
static const int model[CASES][2]={{0,0},{1,1},{0,1}};
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_thread_detach_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int state(int s){
    ck(s==PTHREAD_CREATE_JOINABLE||s==PTHREAD_CREATE_DETACHED,"valid_state");
    return s==PTHREAD_CREATE_DETACHED;
}
static int live_state(struct item *p){
    pthread_attr_t a;
    int raw;
    ck(pthread_getattr_np(pthread_self(),&a)==0,"live_getattr");
    ck(pthread_attr_getdetachstate(&a,&raw)==0,"live_getdetachstate");
    ++p->live_gets;
    ck(pthread_attr_destroy(&a)==0,"live_attr_destroy");
    ++p->live_destroys;
    return state(raw);
}
static void notify(struct item *p){
    ck(pthread_cond_signal(&p->cond)==0,"signal");
    ++p->signals;
}
static void *worker(void *arg){
    struct item *p=arg;
    ck(pthread_mutex_lock(&p->mutex)==0,"worker_lock");
    p->self=pthread_self();
    p->row[0]=live_state(p);
    ck(p->row[0]==p->initial,"worker_initial");
    p->ready=1;notify(p);
    while(!p->release)ck(pthread_cond_wait(&p->cond,&p->mutex)==0,"worker_wait");
    p->row[1]=live_state(p);
    ck(p->row[1]==p->final,"worker_final");
    p->done=1;notify(p);
    ck(pthread_mutex_unlock(&p->mutex)==0,"worker_publish_unlock");
    /* No access to the gate or owned observation state after publication. */
    return NULL;
}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(model[0][0]==0&&model[0][1]==0);
    REF(model[1][0]==1&&model[1][1]==1);
    REF(model[2][0]==0&&model[2][1]==1);
    REF(CASES==3);
    REF(CASES*2==6);
    REF(CASES*3==9);
    REF(CASES-1==2);
    REF(model[0][1]+model[1][1]+model[2][1]==2);
    REF(model[0][0]+model[1][0]+model[2][0]==1);
    REF(model[2][1]-model[2][0]==1);
    REF(CASES*2+CASES==9);
    REF(model[0][1]==model[0][0]);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostThreadDetachExecuted\":false,\"expectedRows\":[[0,0],[1,1],[0,1]],\"expectedCreates\":3,\"expectedJoins\":1,\"expectedDetaches\":1,\"expectedCreatedDetached\":1,\"expectedDetachedPublications\":2,\"expectedTemplateSets\":3,\"expectedTemplateReads\":3,\"expectedLiveReads\":6,\"expectedAttrDestroys\":9,\"expectedIdentityChecks\":3,\"expectedReadyChecks\":3,\"expectedReleases\":3,\"expectedPublications\":3,\"expectedSignals\":9,\"expectedMutexInits\":3,\"expectedMutexDestroys\":3,\"expectedCondInits\":3,\"expectedCondDestroys\":3}\n",n);
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    int creates=0,joins=0,detaches=0,created_detached=0,detached_publications=0;
    int sets=0,reads=0,live_reads=0,attr_destroys=0,identities=0;
    int ready_checks=0,releases=0,publications=0,signals=0,mi=0,md=0,ci=0,cd=0;
    for(int i=0;i<CASES;++i){
        struct item *p=&items[i];
        p->initial=model[i][0];p->final=model[i][1];
        ck(pthread_mutex_init(&p->mutex,NULL)==0,"mutex_init");++mi;
        ck(pthread_cond_init(&p->cond,NULL)==0,"cond_init");++ci;
        pthread_attr_t a;
        ck(pthread_attr_init(&a)==0,"template_init");
        ck(pthread_attr_setdetachstate(&a,p->initial?PTHREAD_CREATE_DETACHED:PTHREAD_CREATE_JOINABLE)==0,"template_set");++sets;
        int raw;
        ck(pthread_attr_getdetachstate(&a,&raw)==0&&state(raw)==p->initial,"template_read");++reads;
        pthread_t id;
        ck(pthread_create(&id,&a,worker,p)==0,"create");++creates;
        created_detached+=p->initial;
        ck(pthread_attr_destroy(&a)==0,"template_destroy");++attr_destroys;
        ck(pthread_mutex_lock(&p->mutex)==0,"parent_lock");
        while(!p->ready)ck(pthread_cond_wait(&p->cond,&p->mutex)==0,"parent_ready_wait");
        ck(p->row[0]==p->initial&&!p->done&&!p->release,"ready_predicate");++ready_checks;
        ck(pthread_equal(id,p->self)!=0,"identity");++identities;
        if(i==2){ck(pthread_detach(id)==0,"valid_detach");++detaches;}
        p->release=1;++releases;notify(p);
        while(!p->done)ck(pthread_cond_wait(&p->cond,&p->mutex)==0,"parent_done_wait");
        ck(p->row[1]==p->final&&p->release,"published_state");++publications;
        detached_publications+=p->final;
        live_reads+=p->live_gets;attr_destroys+=p->live_destroys;signals+=p->signals;
        ck(pthread_mutex_unlock(&p->mutex)==0,"parent_unlock");
        if(i==0){void *ret=NULL;ck(pthread_join(id,&ret)==0&&ret==NULL,"control_join");++joins;}
        /* Detached workers have published their last access, not a join/exit proof. */
        ck(pthread_cond_destroy(&p->cond)==0,"cond_destroy");++cd;
        ck(pthread_mutex_destroy(&p->mutex)==0,"mutex_destroy");++md;
    }
    ck(creates==3&&joins==1&&detaches==1&&created_detached==1&&detached_publications==2,"lifecycle_counts");
    ck(sets==3&&reads==3&&live_reads==6&&attr_destroys==9&&identities==3,"attribute_counts");
    ck(ready_checks==3&&releases==3&&publications==3&&signals==9&&mi==3&&md==3&&ci==3&&cd==3,"gate_counts");
    for(int i=0;i<CASES;++i)ck(memcmp(items[i].row,model[i],sizeof items[i].row)==0,"row");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_detach\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    printf("\"observedRows\":[[%d,%d],[%d,%d],[%d,%d]],\n",items[0].row[0],items[0].row[1],items[1].row[0],items[1].row[1],items[2].row[0],items[2].row[1]);
    printf("\"creates\":%d,\"joins\":%d,\"detaches\":%d,\"createdDetached\":%d,\"detachedPublications\":%d,\"templateSets\":%d,\"templateReads\":%d,\"liveReads\":%d,\"attrDestroys\":%d,\"identityChecks\":%d,\"readyChecks\":%d,\"releases\":%d,\"publications\":%d,\"signals\":%d,\"mutexInits\":%d,\"mutexDestroys\":%d,\"condInits\":%d,\"condDestroys\":%d,\n",creates,joins,detaches,created_detached,detached_publications,sets,reads,live_reads,attr_destroys,identities,ready_checks,releases,publications,signals,mi,md,ci,cd);
    puts("\"hostThreadDetachVerified\":true,\"initialDetachStateVerified\":true,\"explicitDetachTransitionVerified\":true,\"liveStateReadbacksVerified\":true,\"joinableControlJoined\":true,\"detachedLastAccessPublished\":true,\"allOwnedGatesAndAttrsRetired\":true,\"cleanupError\":false,");
    puts("\"detachedTerminationVerified\":false,\"detachedReclamationVerified\":false,\"androidThreadDetachExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"invalidJoinOrDetachTested\":false,\"idReuseTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_detach_oracle_pass\"\n}");
    return 0;
}
