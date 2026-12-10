#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { PHASES=3, MODES=2, OVERRIDE=4 };
static const unsigned plan[PHASES]={2,3,5};
typedef struct {
    size_t stack,guard;
    int detach,inherit,policy,priority,scope;
} View;
typedef struct {
    pthread_t parent;
    size_t page;
    unsigned expected,observed,identity,destroyed,ok;
} Work;
typedef struct {
    unsigned default_gets,guard_sets,default_sets,destroys,creates,joins,identity_checks,worker_reads,template_checks,snapshot_checks,override_checks,restores;
} Counts;
static int view(const pthread_attr_t *a,View *v){
    struct sched_param sp={0};
    if(pthread_attr_getstacksize(a,&v->stack)!=0||pthread_attr_getguardsize(a,&v->guard)!=0||
       pthread_attr_getdetachstate(a,&v->detach)!=0||pthread_attr_getinheritsched(a,&v->inherit)!=0||
       pthread_attr_getschedpolicy(a,&v->policy)!=0||pthread_attr_getschedparam(a,&sp)!=0||
       pthread_attr_getscope(a,&v->scope)!=0)return 0;
    v->priority=sp.sched_priority;return 1;
}
static int same_other(const View *a,const View *b){
    return a->stack==b->stack&&a->detach==b->detach&&a->inherit==b->inherit&&
           a->policy==b->policy&&a->priority==b->priority&&a->scope==b->scope;
}
static int same(const View *a,const View *b){return same_other(a,b)&&a->guard==b->guard;}
static int get_default(pthread_attr_t *a,Counts *c){
    if(pthread_getattr_default_np(a)!=0)return 0;
    c->default_gets++;return 1;
}
static int destroy(pthread_attr_t *a,Counts *c){
    if(pthread_attr_destroy(a)!=0)return 0;
    c->destroys++;return 1;
}
static int set_guard(pthread_attr_t *a,size_t size,Counts *c){
    if(pthread_attr_setguardsize(a,size)!=0)return 0;
    c->guard_sets++;return 1;
}
static int apply(const pthread_attr_t *a,Counts *c){
    if(pthread_setattr_default_np(a)!=0)return 0;
    c->default_sets++;return 1;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static int fixture(void){
    unsigned assertions=0,expected[PHASES*MODES]={0};
    for(unsigned i=0;i<PHASES;i++){expected[2*i]=plan[i];expected[2*i+1]=OVERRIDE;}
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(PHASES==3);CHECK(MODES==2);CHECK(plan[0]==2&&plan[1]==3&&plan[2]==5);
    CHECK(plan[0]<plan[1]&&plan[1]<plan[2]);
    CHECK(OVERRIDE!=plan[0]&&OVERRIDE!=plan[1]&&OVERRIDE!=plan[2]);
    CHECK(expected[0]==2&&expected[1]==4&&expected[2]==3&&expected[3]==4&&expected[4]==5&&expected[5]==4);
    CHECK(PHASES*MODES==6);CHECK(PHASES+1==4);CHECK(2+PHASES*2+1==9);
    CHECK(2+PHASES*4+1==15);CHECK(PHASES*2==6);CHECK(OVERRIDE==4);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadDefaultAttrsExecuted\":false,\"expectedTemplatePages\":",assertions);
    vec(plan,PHASES);printf(",\"expectedWorkerPages\":");vec(expected,PHASES*MODES);
    printf(",\"expectedDefaultGets\":9,\"expectedGuardSets\":4,\"expectedDefaultSets\":4,\"expectedAttrDestroys\":15,\"expectedCreates\":6,\"expectedJoins\":6,\"expectedIdentityChecks\":6,\"expectedWorkerReads\":6,\"expectedTemplateChecks\":3,\"expectedSnapshotChecks\":3,\"expectedOverrideChecks\":3,\"expectedRestores\":1}\n");
    return 0;
}
static void *worker(void *arg){
    Work *w=arg;pthread_attr_t actual;
    w->identity=!pthread_equal(pthread_self(),w->parent);
    if(!w->identity||pthread_getattr_np(pthread_self(),&actual)!=0)return w;
    size_t bytes=0;
    int ok=pthread_attr_getguardsize(&actual,&bytes)==0&&bytes%w->page==0&&bytes/w->page==w->expected;
    if(ok)w->observed=(unsigned)(bytes/w->page);
    if(pthread_attr_destroy(&actual)==0)w->destroyed=1;
    w->ok=ok&&w->destroyed;return w;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *stage){
    printf("{\"hostPthreadDefaultAttrsVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_default_attrs_blocked\"}\n",stage);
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
    long p=sysconf(_SC_PAGESIZE);
    if(p<1024||p>65536)return fail("page_size");
    size_t page=(size_t)p;
    Counts c={0};
    pthread_attr_t baseline,override;
    View initial={0},v={0};
    unsigned templates[PHASES]={0},workers[PHASES*MODES]={0};
    int have_override=0,changed=0;
    const char *failure=NULL;
    if(!get_default(&baseline,&c))return fail("baseline_get");
    if(!view(&baseline,&initial)||initial.detach!=PTHREAD_CREATE_JOINABLE||initial.stack<16*page){
        failure="baseline_view";goto cleanup;
    }
    if(!get_default(&override,&c)){failure="override_get";goto cleanup;}
    have_override=1;
    if(!view(&override,&v)||!same(&initial,&v)||!set_guard(&override,OVERRIDE*page,&c)){
        failure="override_prepare";goto cleanup;
    }
    for(unsigned g=0;g<PHASES;g++){
        pthread_attr_t candidate,current;
        if(!get_default(&candidate,&c)){failure="candidate_get";break;}
        size_t prev=g?plan[g-1]*page:initial.guard;
        int ok=view(&candidate,&v)&&same_other(&initial,&v)&&v.guard==prev;
        if(ok)ok=set_guard(&candidate,plan[g]*page,&c);
        if(ok){ok=apply(&candidate,&c);if(ok)changed=1;}
        if(!destroy(&candidate,&c))ok=0;
        if(!ok){failure="default_apply";break;}
        if(!get_default(&current,&c)){failure="current_get";break;}
        ok=view(&current,&v)&&same_other(&initial,&v)&&v.guard==plan[g]*page;
        if(ok){templates[g]=(unsigned)(v.guard/page);c.template_checks++;}
        if(!destroy(&current,&c))ok=0;
        if(!ok){failure="template_readback";break;}
        if(!view(&baseline,&v)||!same(&initial,&v)){failure="saved_snapshot";break;}
        c.snapshot_checks++;
        if(!view(&override,&v)||!same_other(&initial,&v)||v.guard!=OVERRIDE*page){failure="explicit_snapshot";break;}
        c.override_checks++;
        for(unsigned m=0;m<MODES;m++){
            Work w={0};w.parent=pthread_self();w.page=page;w.expected=m?OVERRIDE:plan[g];
            pthread_t t;void *ret=NULL;
            if(pthread_create(&t,m?&override:NULL,worker,&w)!=0){failure="worker_create";break;}
            c.creates++;
            if(pthread_join(t,&ret)!=0)return fail("worker_join");
            c.joins++;c.destroys+=w.destroyed;
            if(ret!=&w||!w.ok||w.identity!=1||w.observed!=w.expected){failure="worker_readback";break;}
            c.identity_checks++;c.worker_reads++;workers[g*MODES+m]=w.observed;
        }
        if(failure)break;
    }
cleanup:
    if(changed){
        if(!apply(&baseline,&c))failure="restore_apply";
        else{
            pthread_attr_t restored;
            if(!get_default(&restored,&c))failure="restore_get";
            else{
                int ok=view(&restored,&v)&&same(&initial,&v);
                if(!destroy(&restored,&c))ok=0;
                if(ok)c.restores++;else failure="restore_readback";
            }
        }
    }
    if(have_override&&!destroy(&override,&c))failure="override_destroy";
    if(!destroy(&baseline,&c))failure="baseline_destroy";
    if(failure)return fail(failure);
    if(c.default_gets!=9||c.guard_sets!=4||c.default_sets!=4||c.destroys!=15||
       c.creates!=6||c.joins!=6||c.identity_checks!=6||c.worker_reads!=6||
       c.template_checks!=3||c.snapshot_checks!=3||c.override_checks!=3||c.restores!=1)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_default_attrs\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,rev);
    printf("\"observedTemplatePages\":");vec(templates,PHASES);printf(",\n\"observedWorkerPages\":");vec(workers,PHASES*MODES);printf(",\n");
    printf("\"defaultGets\":%u,\"guardSets\":%u,\"defaultSets\":%u,\"attrDestroys\":%u,\"creates\":%u,\"joins\":%u,\"identityChecks\":%u,\"workerReads\":%u,\"templateChecks\":%u,\"snapshotChecks\":%u,\"overrideChecks\":%u,\"restores\":%u,\n",
           c.default_gets,c.guard_sets,c.default_sets,c.destroys,c.creates,c.joins,c.identity_checks,c.worker_reads,c.template_checks,c.snapshot_checks,c.override_checks,c.restores);
    printf("\"hostPthreadDefaultAttrsVerified\":true,\"defaultTemplateReadbackVerified\":true,\"nullAttrInheritanceVerified\":true,\"explicitOverrideVerified\":true,\"savedSnapshotsPreserved\":true,\"unrelatedTemplateFieldsPreserved\":true,\"originalTemplateRestored\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadDefaultAttrsExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"guardProtectionTested\":false,\"stackExhaustionTested\":false,\"workerStackExtentTested\":false,\"concurrentDefaultMutationsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\"originalTemplateValuesRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pthread_default_attrs_oracle_pass\"\n}\n");
    return 0;
}
