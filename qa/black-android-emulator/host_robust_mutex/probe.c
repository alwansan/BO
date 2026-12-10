#define _GNU_SOURCE
#include <pthread.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/utsname.h>

enum { CYCLES=2, WORDS=8 };
typedef struct {
    pthread_mutex_t mutex;
    unsigned epoch,dirty,owner_entries,validator_entries;
    uint32_t words[WORDS];
} Shared;
static uint32_t value(unsigned epoch,unsigned i){
    return 1000u+epoch*137u+i*23u;
}
static uint32_t partial(unsigned epoch,unsigned i){
    return i<WORDS/2?value(epoch,i):value(epoch-1,i);
}
static unsigned compare_words(const Shared *s,unsigned epoch,int dirty){
    unsigned n=0;
    for(unsigned i=0;i<WORDS;i++)
        if(s->words[i]==(dirty?partial(epoch,i):value(epoch,i)))n++;
    return n;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static int fixture(void){
    unsigned assertions=0;
    uint32_t w[WORDS];
    unsigned partial_counts[CYCLES]={0},complete_counts[CYCLES]={0},changed[CYCLES]={0};
    for(unsigned g=1;g<=CYCLES;g++){
        for(unsigned i=0;i<WORDS;i++){
            w[i]=partial(g,i);
            partial_counts[g-1]+=(w[i]==partial(g,i));
            changed[g-1]+=(w[i]!=value(g-1,i));
        }
        for(unsigned i=0;i<WORDS;i++)w[i]=value(g,i);
        for(unsigned i=0;i<WORDS;i++)complete_counts[g-1]+=(w[i]==value(g,i));
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(CYCLES==2);CHECK(WORDS==8);CHECK(WORDS%2==0);
    CHECK(partial_counts[0]==8);CHECK(partial_counts[1]==8);
    CHECK(complete_counts[0]==8);CHECK(complete_counts[1]==8);
    CHECK(changed[0]==4);CHECK(changed[1]==4);CHECK(value(0,0)!=value(1,0));
    CHECK(CYCLES*WORDS==16);CHECK((CYCLES*2+1)*WORDS==40);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostRobustMutexExecuted\":false,\"expectedPartialCounts\":",assertions);
    vec(partial_counts,CYCLES);printf(",\"expectedCompleteCounts\":");vec(complete_counts,CYCLES);
    printf(",\"expectedForks\":3,\"expectedReaps\":3,\"expectedOwnerExits\":2,\"expectedNormalAcquisitions\":5,\"expectedOwnerDeadAcquisitions\":2,\"expectedConsistentCalls\":2,\"expectedUnlocks\":5,\"expectedPartialComparedWords\":16,\"expectedCompleteComparedWords\":40,\"expectedChildIdentityChecks\":3,\"expectedAttrChecks\":2,\"expectedAttrDestroys\":1,\"expectedMutexDestroys\":1,\"expectedUnmaps\":1}\n");
    return 0;
}
static int owner(Shared *s,unsigned epoch,pid_t parent){
    if(getpid()==parent||getppid()!=parent)return 1;
    if(pthread_mutex_lock(&s->mutex)!=0)return 2;
    if(s->epoch!=epoch-1||s->dirty!=0||compare_words(s,epoch-1,0)!=WORDS){
        (void)pthread_mutex_unlock(&s->mutex);return 3;
    }
    s->dirty=1;s->epoch=epoch;
    for(unsigned i=0;i<WORDS/2;i++)s->words[i]=value(epoch,i);
    s->owner_entries++;
    /* Deliberate normal process exit with an owned robust mutex. */
    _exit(0);
}
static int validator(Shared *s,pid_t parent){
    if(getpid()==parent||getppid()!=parent)return 1;
    if(pthread_mutex_lock(&s->mutex)!=0)return 2;
    int ok=s->epoch==CYCLES&&s->dirty==0&&compare_words(s,CYCLES,0)==WORDS;
    if(ok)s->validator_entries++;
    if(pthread_mutex_unlock(&s->mutex)!=0)return 3;
    return ok?0:4;
}
static int reap(pid_t p){
    int status=0;
    return waitpid(p,&status,0)==p&&WIFEXITED(status)&&WEXITSTATUS(status)==0;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostRobustMutexVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_robust_mutex_blocked\"}\n",s);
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
    Shared *s=mmap(NULL,sizeof *s,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
    if(s==MAP_FAILED)return fail("map");
    memset(s,0,sizeof *s);
    pthread_mutexattr_t a;
    int kind=0;
    if(pthread_mutexattr_init(&a)!=0)return fail("attr_init");
    if(pthread_mutexattr_setpshared(&a,PTHREAD_PROCESS_SHARED)!=0||
       pthread_mutexattr_getpshared(&a,&kind)!=0||kind!=PTHREAD_PROCESS_SHARED)return fail("shared_attr");
    if(pthread_mutexattr_setrobust(&a,PTHREAD_MUTEX_ROBUST)!=0||
       pthread_mutexattr_getrobust(&a,&kind)!=0||kind!=PTHREAD_MUTEX_ROBUST)return fail("robust_attr");
    if(pthread_mutex_init(&s->mutex,&a)!=0)return fail("mutex_init");
    if(pthread_mutexattr_destroy(&a)!=0)return fail("attr_destroy");
    for(unsigned i=0;i<WORDS;i++)s->words[i]=value(0,i);
    unsigned forks=0,reaps=0,owner_exits=0,normal=0,owner_dead=0,consistent=0,unlocks=0,partial_words=0,complete_words=0;
    unsigned partial_counts[CYCLES]={0},complete_counts[CYCLES]={0};
    pid_t parent=getpid();
    for(unsigned g=1;g<=CYCLES;g++){
        pid_t p=fork();
        if(p==0)_exit(owner(s,g,parent));
        if(p<0)return fail("owner_fork");
        forks++;
        if(!reap(p))return fail("owner_reap");
        reaps++;owner_exits++;
        int rc=pthread_mutex_lock(&s->mutex);
        if(rc!=EOWNERDEAD){
            if(rc==0)(void)pthread_mutex_unlock(&s->mutex);
            return fail("owner_dead");
        }
        owner_dead++;
        partial_counts[g-1]=compare_words(s,g,1);
        if(s->epoch!=g||s->dirty!=1||s->owner_entries!=g||partial_counts[g-1]!=WORDS)return fail("partial_oracle");
        partial_words+=partial_counts[g-1];
        for(unsigned i=0;i<WORDS;i++)s->words[i]=value(g,i);
        s->dirty=0;
        if(pthread_mutex_consistent(&s->mutex)!=0)return fail("consistent");
        consistent++;
        if(pthread_mutex_unlock(&s->mutex)!=0)return fail("repair_unlock");
        unlocks++;
        if(pthread_mutex_lock(&s->mutex)!=0)return fail("normal_reacquire");
        normal++;
        complete_counts[g-1]=compare_words(s,g,0);
        if(s->epoch!=g||s->dirty!=0||complete_counts[g-1]!=WORDS)return fail("complete_oracle");
        complete_words+=complete_counts[g-1];
        if(pthread_mutex_unlock(&s->mutex)!=0)return fail("normal_unlock");
        unlocks++;
    }
    pid_t p=fork();
    if(p==0)_exit(validator(s,parent));
    if(p<0)return fail("validator_fork");
    forks++;
    if(!reap(p))return fail("validator_reap");
    reaps++;
    if(s->owner_entries!=CYCLES||s->validator_entries!=1)return fail("child_accounting");
    /* Each successful child exit proves its ordinary acquisition and full initial/final view. */
    normal+=s->owner_entries+s->validator_entries;
    complete_words+=(s->owner_entries+s->validator_entries)*WORDS;
    unlocks+=s->validator_entries;
    unsigned identities=s->owner_entries+s->validator_entries;
    if(forks!=3||reaps!=3||owner_exits!=2||normal!=5||owner_dead!=2||consistent!=2||unlocks!=5||partial_words!=16||complete_words!=40||identities!=3)return fail("accounting");
    if(pthread_mutex_destroy(&s->mutex)!=0)return fail("mutex_destroy");
    if(munmap(s,sizeof *s)!=0)return fail("unmap");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_robust_mutex\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,rev);
    printf("\"observedPartialCounts\":");vec(partial_counts,CYCLES);printf(",\n\"observedCompleteCounts\":");vec(complete_counts,CYCLES);printf(",\n");
    printf("\"forks\":%u,\"reaps\":%u,\"ownerExits\":%u,\"normalAcquisitions\":%u,\"ownerDeadAcquisitions\":%u,\"consistentCalls\":%u,\"unlocks\":%u,\"partialComparedWords\":%u,\"completeComparedWords\":%u,\"childIdentityChecks\":%u,\"attrChecks\":2,\"attrDestroys\":1,\"mutexDestroys\":1,\"unmaps\":1,\n",forks,reaps,owner_exits,normal,owner_dead,consistent,unlocks,partial_words,complete_words,identities);
    printf("\"hostRobustMutexVerified\":true,\"sharedRobustAttributesVerified\":true,\"ownedOwnerExitVerified\":true,\"ownerDeadAcquisitionVerified\":true,\"partialStateVerified\":true,\"consistentRepairVerified\":true,\"normalReacquisitionVerified\":true,\"freshChildReadbackVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidRobustMutexExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"unrecoverableStateTested\":false,\"externalProcessesTargeted\":false,\"forcedTerminationUsed\":false,\"contendedWaitTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawProcessIdsRetained\":false,\"rawAddressesRetained\":false,\"rawPayloadRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_robust_mutex_oracle_pass\"\n}\n");
    return 0;
}
