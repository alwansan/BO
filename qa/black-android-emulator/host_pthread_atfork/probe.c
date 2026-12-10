#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/wait.h>

enum { ROUNDS=3, EVENTS=6 };
typedef struct {
    uint32_t count, current, overflow;
    uint32_t codes[EVENTS], states[EVENTS];
} Report;
static Report local;
static const uint32_t seeds[ROUNDS]={17,41,89};
static const uint32_t p_order[EVENTS]={2,1,0,3,4,5};
static const uint32_t c_order[EVENTS]={2,1,0,6,7,8};
static const uint32_t p_states[ROUNDS][EVENTS]={
    {564,18614,24574,24694,28655,28327},
    {1356,44750,35289,50684,34552,26365},
    {2940,31501,56719,37143,46346,22441},
};
static const uint32_t c_states[ROUNDS][EVENTS]={
    {564,18614,24574,24697,28757,31696},
    {1356,44750,35289,50687,34654,29734},
    {2940,31501,56719,37146,46448,25810},
};
static uint32_t advance(uint32_t state,uint32_t code){
    return (state*UINT32_C(33)+code+1u)%UINT32_C(65521);
}
static void event(uint32_t code){
    if(local.count>=EVENTS){local.overflow=1;return;}
    unsigned i=local.count;
    local.current=advance(local.current,code);
    local.codes[i]=code;local.states[i]=local.current;local.count=i+1;
}
/* Handlers use only bounded arithmetic and owned process-local storage. */
static void prep0(void){event(0);}
static void prep1(void){event(1);}
static void prep2(void){event(2);}
static void par0(void){event(3);}
static void par1(void){event(4);}
static void par2(void){event(5);}
static void child0(void){event(6);}
static void child1(void){event(7);}
static void child2(void){event(8);}
static int matches(const Report *r,const uint32_t *codes,const uint32_t *states){
    if(r->count!=EVENTS||r->overflow||r->current!=states[EVENTS-1])return 0;
    for(unsigned i=0;i<EVENTS;i++)if(r->codes[i]!=codes[i]||r->states[i]!=states[i])return 0;
    return 1;
}
static void print_vector(const uint32_t *x,unsigned n){
    printf("[");
    for(unsigned i=0;i<n;i++)printf("%s%" PRIu32,i?",":"",x[i]);
    printf("]");
}
static void print_model(const uint32_t x[ROUNDS][EVENTS]){
    printf("[");
    for(unsigned i=0;i<ROUNDS;i++){if(i)printf(",");print_vector(x[i],EVENTS);}
    printf("]");
}
static void print_reports(const Report x[ROUNDS],int state){
    printf("[");
    for(unsigned i=0;i<ROUNDS;i++){if(i)printf(",");print_vector(state?x[i].states:x[i].codes,EVENTS);}
    printf("]");
}
static int fixture(void){
    unsigned assertions=0;
    int correct=1,common=1,diverge=1;
    for(unsigned g=0;g<ROUNDS;g++){
        uint32_t p=seeds[g],c=seeds[g];
        for(unsigned i=0;i<EVENTS;i++){
            p=advance(p,p_order[i]);c=advance(c,c_order[i]);
            if(p!=p_states[g][i]||c!=c_states[g][i])correct=0;
            if(i<3&&p!=c)common=0;
            if(i>=3&&p==c)diverge=0;
        }
    }
#define CHECK(c) do{if(!(c))return 1;assertions++;}while(0)
    CHECK(ROUNDS==3);
    CHECK(EVENTS==6);
    CHECK(seeds[0]==17&&seeds[1]==41&&seeds[2]==89);
    CHECK(p_order[0]==2&&p_order[1]==1&&p_order[2]==0);
    CHECK(c_order[0]==2&&c_order[1]==1&&c_order[2]==0);
    CHECK(p_order[3]==3&&p_order[4]==4&&p_order[5]==5);
    CHECK(c_order[3]==6&&c_order[4]==7&&c_order[5]==8);
    CHECK(correct);
    CHECK(common);
    CHECK(diverge);
    CHECK(ROUNDS*EVENTS*2==36);
    CHECK(ROUNDS*9==27);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadAtforkExecuted\":false,\"expectedSeeds\":",assertions);print_vector(seeds,ROUNDS);
    printf(",\"expectedParentOrder\":");print_vector(p_order,EVENTS);
    printf(",\"expectedChildOrder\":");print_vector(c_order,EVENTS);
    printf(",\"expectedParentStates\":");print_model(p_states);
    printf(",\"expectedChildStates\":");print_model(c_states);
    printf(",\"expectedRegistrations\":3,\"expectedForks\":3,\"expectedReaps\":3,\"expectedPrepareCalls\":9,\"expectedParentCalls\":9,\"expectedChildCalls\":9,\"expectedUniqueHandlerInvocations\":27,\"expectedTraceEntries\":36,\"expectedStateEntries\":36,\"expectedSharedPrefixChecks\":9,\"expectedDivergenceChecks\":9,\"expectedParentPreservationChecks\":3,\"expectedPipeCloses\":6}\n");
    return 0;
}
static int safe_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *stage){
    printf("{\"hostPthreadAtforkVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_atfork_blocked\"}\n",stage);
    return 1;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return fixture();
    if(argc!=1)return 2;
#if !defined(__linux__) || !defined(__GLIBC__) || !defined(__x86_64__)
    return fail("host_abi");
#endif
    struct utsname u;const char *run=getenv("GITHUB_RUN_ID"),*revision=getenv("GITHUB_SHA");
    if(uname(&u)!=0||strcmp(u.machine,"x86_64")||geteuid()==0||!safe_env(run,0)||!safe_env(revision,1))return fail("host_scope");
    if(pthread_atfork(prep0,par0,child0)!=0)return fail("registration_0");
    if(pthread_atfork(prep1,par1,child1)!=0)return fail("registration_1");
    if(pthread_atfork(prep2,par2,child2)!=0)return fail("registration_2");
    Report parents[ROUNDS]={0},children[ROUNDS]={0};
    unsigned forks=0,reaps=0,closed=0,prefix=0,diverge=0,preserved=0;
    for(unsigned g=0;g<ROUNDS;g++){
        int fd[2];if(pipe(fd)!=0)return fail("pipe");
        memset(&local,0,sizeof(local));local.current=seeds[g];
        pid_t pid=fork();
        if(pid<0){close(fd[0]);close(fd[1]);return fail("fork");}
        if(pid==0){
            if(close(fd[0])!=0)_exit(2);
            ssize_t sent=write(fd[1],&local,sizeof(local));
            int done=close(fd[1]);
            _exit(sent==(ssize_t)sizeof(local)&&done==0?0:3);
        }
        forks++;
        parents[g]=local;
        int close_write=close(fd[1]);if(close_write==0)closed++;
        int status=0;pid_t reaped=waitpid(pid,&status,0);
        if(reaped==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0)reaps++;
        /* One bounded report fits in a pipe; no read retry or external source. */
        ssize_t got=read(fd[0],&children[g],sizeof(Report));
        unsigned char extra=0;
        ssize_t eof=read(fd[0],&extra,1);
        int close_read=close(fd[0]);if(close_read==0)closed++;
        if(close_write||close_read||reaped!=pid||!WIFEXITED(status)||WEXITSTATUS(status)!=0||
           got!=(ssize_t)sizeof(Report)||eof!=0)return fail("owned_report");
        if(!matches(&parents[g],p_order,p_states[g])||!matches(&children[g],c_order,c_states[g]))return fail("exact_trace");
        if(!matches(&local,p_order,p_states[g]))return fail("parent_preservation");
        preserved++;
        for(unsigned i=0;i<EVENTS;i++){
            if(i<3){
                if(parents[g].codes[i]!=children[g].codes[i]||parents[g].states[i]!=children[g].states[i])return fail("common_prepare");
                prefix++;
            }else{
                if(parents[g].codes[i]==children[g].codes[i]||parents[g].states[i]==children[g].states[i])return fail("branch_isolation");
                diverge++;
            }
        }
    }
    if(forks!=3||reaps!=3||closed!=6||prefix!=9||diverge!=9||preserved!=3)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_atfork\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,revision);
    printf("\"observedSeeds\":");print_vector(seeds,ROUNDS);
    printf(",\n\"observedParentOrders\":");print_reports(parents,0);
    printf(",\n\"observedChildOrders\":");print_reports(children,0);
    printf(",\n\"observedParentStates\":");print_reports(parents,1);
    printf(",\n\"observedChildStates\":");print_reports(children,1);printf(",\n");
    printf("\"registrations\":3,\"forks\":%u,\"reaps\":%u,\"prepareCalls\":%u,\"parentCalls\":%u,\"childCalls\":%u,\"uniqueHandlerInvocations\":%u,\"traceEntries\":%u,\"stateEntries\":%u,\n",forks,reaps,prefix,diverge,diverge,prefix+2*diverge,2*(prefix+diverge),2*(prefix+diverge));
    printf("\"sharedPrefixChecks\":%u,\"divergenceChecks\":%u,\"parentPreservationChecks\":%u,\"pipeCloses\":%u,\n",prefix,diverge,preserved,closed);
    printf("\"hostPthreadAtforkVerified\":true,\"reversePrepareOrderVerified\":true,\"forwardParentOrderVerified\":true,\"forwardChildOrderVerified\":true,\"commonPrepareStateVerified\":true,\"divergentBranchStateVerified\":true,\"parentPreservedVerified\":true,\"ownedChildrenAndPipesRetired\":true,\"handlersRetainedUntilProcessExit\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadAtforkExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"multithreadedForkTested\":false,\"execTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawPidsRetained\":false,\"rawDescriptorsRetained\":false,\"rawAddressesRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pthread_atfork_oracle_pass\"\n}\n");
    return 0;
}
