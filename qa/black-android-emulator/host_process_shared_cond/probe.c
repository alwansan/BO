#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/utsname.h>

enum { CHILDREN=2, GENERATIONS=3, BYTES=64 };
static const uint32_t hashes[GENERATIONS]={1708433797u,3111169477u,4034707493u};
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t data,progress;
    unsigned epoch,error,ready[CHILDREN],ack[CHILDREN],identity[CHILDREN];
    unsigned waits[CHILDREN],wakes[CHILDREN],ready_signals[CHILDREN],ack_signals[CHILDREN];
    unsigned compared[CHILDREN][GENERATIONS];
    uint32_t seen[CHILDREN][GENERATIONS];
    unsigned char payload[BYTES];
} Shared;
static unsigned char byte_at(unsigned g,unsigned i){
    return (unsigned char)((g*37u+i*11u+(i/4u)*3u)&255u);
}
static uint32_t digest(const unsigned char *v){
    uint32_t h=2166136261u;
    for(unsigned i=0;i<BYTES;i++)h=(h^v[i])*16777619u;
    return h;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static void hashvec(const uint32_t *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",(unsigned)v[i]);printf("]");
}
static void hashrows(const Shared *s){
    printf("[");for(unsigned r=0;r<CHILDREN;r++){
        if(r)printf(",");
        hashvec(s?s->seen[r]:hashes,GENERATIONS);
    }printf("]");
}
static void byterows(const Shared *s){
    const unsigned expected[GENERATIONS]={BYTES,BYTES,BYTES};
    printf("[");for(unsigned r=0;r<CHILDREN;r++){
        if(r)printf(",");
        vec(s?s->compared[r]:expected,GENERATIONS);
    }printf("]");
}
static int fixture(void){
    unsigned assertions=0;unsigned char payload[BYTES];uint32_t observed[GENERATIONS]={0};
    for(unsigned g=1;g<=GENERATIONS;g++){
        for(unsigned i=0;i<BYTES;i++)payload[i]=byte_at(g,i);
        observed[g-1]=digest(payload);
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(CHILDREN==2);CHECK(GENERATIONS==3);CHECK(BYTES==64);
    CHECK(observed[0]==hashes[0]);CHECK(observed[1]==hashes[1]);CHECK(observed[2]==hashes[2]);
    CHECK(hashes[0]!=hashes[1]&&hashes[1]!=hashes[2]&&hashes[0]!=hashes[2]);
    CHECK(CHILDREN*GENERATIONS==6);CHECK(CHILDREN*GENERATIONS*BYTES==384);
    CHECK(GENERATIONS*BYTES==192);CHECK(2*CHILDREN*GENERATIONS==12);CHECK(CHILDREN+1==3);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostProcessSharedCondExecuted\":false,\"expectedHashRows\":",assertions);
    hashrows(NULL);printf(",\"expectedByteRows\":");byterows(NULL);
    printf(",\"expectedForks\":2,\"expectedReaps\":2,\"expectedPublications\":3,\"expectedBroadcasts\":3,\"expectedReadySignals\":6,\"expectedAckSignals\":6,\"expectedReadyChecks\":6,\"expectedAckChecks\":6,\"expectedComparedBytes\":384,\"expectedPublishedBytes\":192,\"expectedWorkerIdentityChecks\":2,\"expectedMinWaitsPerChild\":3,\"expectedSharedAttrChecks\":2,\"expectedAttrDestroys\":2,\"expectedCondDestroys\":2,\"expectedMutexDestroys\":1,\"expectedUnmaps\":1}\n");
    return 0;
}
static int stop_locked(Shared *s){
    s->error=1;
    (void)pthread_cond_broadcast(&s->data);
    (void)pthread_cond_broadcast(&s->progress);
    (void)pthread_mutex_unlock(&s->mutex);
    return 1;
}
static int child(Shared *s,unsigned r,pid_t parent){
    for(unsigned g=1;g<=GENERATIONS;g++){
        if(pthread_mutex_lock(&s->mutex)!=0)return 1;
        if(s->error){(void)pthread_mutex_unlock(&s->mutex);return 1;}
        if(g==1){
            if(getpid()==parent||getppid()!=parent)return stop_locked(s);
            s->identity[r]=1;
        }
        if(s->epoch!=g-1||s->ready[r]!=g-1||s->ack[r]!=g-1)return stop_locked(s);
        s->ready[r]=g;
        if(pthread_cond_signal(&s->progress)!=0)return stop_locked(s);
        s->ready_signals[r]++;
        while(s->epoch<g&&!s->error){
            s->waits[r]++;
            if(pthread_cond_wait(&s->data,&s->mutex)!=0)return stop_locked(s);
            s->wakes[r]++;
        }
        if(s->error){(void)pthread_mutex_unlock(&s->mutex);return 1;}
        if(s->epoch!=g)return stop_locked(s);
        for(unsigned i=0;i<BYTES;i++){
            if(s->payload[i]!=byte_at(g,i))return stop_locked(s);
            s->compared[r][g-1]++;
        }
        s->seen[r][g-1]=digest(s->payload);
        if(s->seen[r][g-1]!=hashes[g-1])return stop_locked(s);
        s->ack[r]=g;
        if(pthread_cond_signal(&s->progress)!=0)return stop_locked(s);
        s->ack_signals[r]++;
        if(pthread_mutex_unlock(&s->mutex)!=0)return 1;
    }
    return 0;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostProcessSharedCondVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_process_shared_cond_blocked\"}\n",s);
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
    pthread_mutexattr_t ma;pthread_condattr_t ca;
    int have_ma=0,have_ca=0,have_m=0,have_data=0,have_progress=0,kind=0;
    unsigned attr_checks=0,attr_destroys=0,cond_destroys=0,mutex_destroys=0,forks=0,reaps=0;
    unsigned publications=0,broadcasts=0,ready_checks=0,ack_checks=0,compared=0,published=0,parent_waits=0,parent_wakes=0;
    unsigned ready_signals=0,ack_signals=0,identities=0;
    const char *failure=NULL;
    pid_t pids[CHILDREN]={0},parent=getpid();
    if(pthread_mutexattr_init(&ma)!=0){failure="mutex_attr";goto done;}have_ma=1;
    if(pthread_condattr_init(&ca)!=0){failure="cond_attr";goto done;}have_ca=1;
    if(pthread_mutexattr_setpshared(&ma,PTHREAD_PROCESS_SHARED)!=0||
       pthread_mutexattr_getpshared(&ma,&kind)!=0||kind!=PTHREAD_PROCESS_SHARED){failure="shared_mutex_attr";goto done;}
    attr_checks++;
    if(pthread_condattr_setpshared(&ca,PTHREAD_PROCESS_SHARED)!=0||
       pthread_condattr_getpshared(&ca,&kind)!=0||kind!=PTHREAD_PROCESS_SHARED){failure="shared_cond_attr";goto done;}
    attr_checks++;
    if(pthread_mutex_init(&s->mutex,&ma)!=0){failure="mutex_init";goto done;}have_m=1;
    if(pthread_cond_init(&s->data,&ca)!=0){failure="data_init";goto done;}have_data=1;
    if(pthread_cond_init(&s->progress,&ca)!=0){failure="progress_init";goto done;}have_progress=1;
    if(pthread_mutexattr_destroy(&ma)!=0){failure="mutex_attr_destroy";goto done;}
    have_ma=0;attr_destroys++;
    if(pthread_condattr_destroy(&ca)!=0){failure="cond_attr_destroy";goto done;}
    have_ca=0;attr_destroys++;
    for(unsigned r=0;r<CHILDREN;r++){
        pid_t pid=fork();
        if(pid==0)_exit(child(s,r,parent));
        if(pid<0){failure="fork";break;}
        pids[r]=pid;forks++;
    }
    if(!failure)for(unsigned g=1;g<=GENERATIONS;g++){
        if(pthread_mutex_lock(&s->mutex)!=0){failure="parent_lock";break;}
        while((s->ready[0]<g||s->ready[1]<g)&&!s->error){
            parent_waits++;
            if(pthread_cond_wait(&s->progress,&s->mutex)!=0){failure="ready_wait";break;}
            parent_wakes++;
        }
        if(!failure&&s->error)failure="child_failure";
        if(!failure)for(unsigned r=0;r<CHILDREN;r++){
            if(s->ready[r]!=g||s->ack[r]!=g-1||s->waits[r]<g||s->identity[r]!=1){failure="ready_predicate";break;}
            ready_checks++;
        }
        if(!failure&&s->epoch!=g-1)failure="parent_epoch";
        if(!failure){
            for(unsigned i=0;i<BYTES;i++)s->payload[i]=byte_at(g,i);
            s->epoch=g;publications++;published+=BYTES;
            if(pthread_cond_broadcast(&s->data)!=0)failure="broadcast";
            else broadcasts++;
        }
        if(!failure)while((s->ack[0]<g||s->ack[1]<g)&&!s->error){
            parent_waits++;
            if(pthread_cond_wait(&s->progress,&s->mutex)!=0){failure="ack_wait";break;}
            parent_wakes++;
        }
        if(!failure&&s->error)failure="child_failure";
        if(!failure)for(unsigned r=0;r<CHILDREN;r++){
            if(s->ack[r]!=g||s->seen[r][g-1]!=hashes[g-1]||s->compared[r][g-1]!=BYTES){failure="ack_predicate";break;}
            ack_checks++;compared+=s->compared[r][g-1];
        }
        if(failure){(void)stop_locked(s);break;}
        if(pthread_mutex_unlock(&s->mutex)!=0){failure="parent_unlock";break;}
    }
    if(failure&&forks&&pthread_mutex_lock(&s->mutex)==0)(void)stop_locked(s);
    for(unsigned r=0;r<forks;r++){
        int status=0;
        if(waitpid(pids[r],&status,0)!=pids[r])return fail("reap");
        reaps++;
        if(!WIFEXITED(status)||WEXITSTATUS(status)!=0)failure="child_exit";
    }
    if(!failure)for(unsigned r=0;r<CHILDREN;r++){
        if(s->ready[r]!=GENERATIONS||s->ack[r]!=GENERATIONS||
           s->waits[r]<GENERATIONS||s->wakes[r]!=s->waits[r]||
           s->ready_signals[r]!=GENERATIONS||s->ack_signals[r]!=GENERATIONS||s->identity[r]!=1){failure="child_accounting";break;}
        ready_signals+=s->ready_signals[r];ack_signals+=s->ack_signals[r];identities+=s->identity[r];
    }
done:
    if(have_progress){if(pthread_cond_destroy(&s->progress)!=0)failure="progress_destroy";else cond_destroys++;}
    if(have_data){if(pthread_cond_destroy(&s->data)!=0)failure="data_destroy";else cond_destroys++;}
    if(have_m){if(pthread_mutex_destroy(&s->mutex)!=0)failure="mutex_destroy";else mutex_destroys++;}
    if(have_ca){if(pthread_condattr_destroy(&ca)!=0)failure="cond_attr_destroy";else attr_destroys++;}
    if(have_ma){if(pthread_mutexattr_destroy(&ma)!=0)failure="mutex_attr_destroy";else attr_destroys++;}
    uint32_t seen[CHILDREN][GENERATIONS];unsigned bytes[CHILDREN][GENERATIONS],waits[CHILDREN],wakes[CHILDREN];
    memcpy(seen,s->seen,sizeof seen);memcpy(bytes,s->compared,sizeof bytes);
    memcpy(waits,s->waits,sizeof waits);memcpy(wakes,s->wakes,sizeof wakes);
    if(munmap(s,sizeof *s)!=0)return fail("unmap");
    if(failure)return fail(failure);
    if(forks!=2||reaps!=2||publications!=3||broadcasts!=3||ready_signals!=6||ack_signals!=6||
       ready_checks!=6||ack_checks!=6||compared!=384||published!=192||identities!=2||
       attr_checks!=2||attr_destroys!=2||cond_destroys!=2||mutex_destroys!=1||parent_waits!=parent_wakes)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_process_shared_cond\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,rev);
    printf("\"observedHashRows\":[");for(unsigned r=0;r<CHILDREN;r++){if(r)printf(",");hashvec(seen[r],GENERATIONS);}printf("],\n");
    printf("\"observedByteRows\":[");for(unsigned r=0;r<CHILDREN;r++){if(r)printf(",");vec(bytes[r],GENERATIONS);}printf("],\n");
    printf("\"childWaits\":");vec(waits,CHILDREN);printf(",\n\"childWakes\":");vec(wakes,CHILDREN);printf(",\n");
    printf("\"parentWaits\":%u,\"parentWakes\":%u,\"forks\":%u,\"reaps\":%u,\"publications\":%u,\"broadcasts\":%u,\"readySignals\":%u,\"ackSignals\":%u,\"readyChecks\":%u,\"ackChecks\":%u,\"comparedBytes\":%u,\"publishedBytes\":%u,\"workerIdentityChecks\":%u,\"sharedAttrChecks\":%u,\"attrDestroys\":%u,\"condDestroys\":%u,\"mutexDestroys\":%u,\"unmaps\":1,\n",parent_waits,parent_wakes,forks,reaps,publications,broadcasts,ready_signals,ack_signals,ready_checks,ack_checks,compared,published,identities,attr_checks,attr_destroys,cond_destroys,mutex_destroys);
    printf("\"hostProcessSharedCondVerified\":true,\"sharedAttributeReadbackVerified\":true,\"predicateGatedBroadcastVerified\":true,\"twoChildPayloadViewsVerified\":true,\"acknowledgedGenerationsVerified\":true,\"childProcessIdentityVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidProcessSharedCondExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"wakeOrderVerified\":false,\"spuriousWakeRequired\":false,\"timeoutBehaviorTested\":false,\"robustMutexTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawProcessIdsRetained\":false,\"rawAddressesRetained\":false,\"rawPayloadRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_process_shared_cond_oracle_pass\"\n}\n");
    return 0;
}
