#define _GNU_SOURCE
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, STEPS=8, LOCKS=2, CAPACITY=12 };
typedef struct {
    pthread_spinlock_t lock;
    atomic_uint inside;
    unsigned count,ledger[CAPACITY];
} Slot;
typedef struct {
    unsigned role,acquires,releases,guard_checks,identity,error;
    pthread_t parent;
    Slot *slots;
} Work;
static const unsigned expected_sums[LOCKS]={2448,2460};
static const unsigned expected_masks[LOCKS]={0x555555u,0xaaaaaau};
static unsigned token(unsigned role,unsigned step){return (role+1)*100+step+1;}
static int decode(unsigned value,unsigned *role,unsigned *step){
    unsigned r=value/100,s=value%100;
    if(r<1||r>ROLES||s<1||s>STEPS)return 0;
    *role=r-1;*step=s-1;return 1;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static int fixture(void){
    unsigned assertions=0,sums[LOCKS]={0},masks[LOCKS]={0},counts[LOCKS]={0},roles[ROLES]={0};
    int valid=1;
    for(unsigned r=0;r<ROLES;r++)for(unsigned s=0;s<STEPS;s++){
        unsigned k=s%LOCKS,v=token(r,s),rr=0,ss=0,bit=1u<<(r*STEPS+s);
        if(!decode(v,&rr,&ss)||rr!=r||ss!=s||(masks[k]&bit))valid=0;
        counts[k]++;sums[k]+=v;masks[k]|=bit;roles[r]++;
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(ROLES==3);CHECK(STEPS==8);CHECK(LOCKS==2);CHECK(valid);
    CHECK(counts[0]==CAPACITY&&counts[1]==CAPACITY);
    CHECK(sums[0]==expected_sums[0]&&sums[1]==expected_sums[1]);
    CHECK(masks[0]==expected_masks[0]&&masks[1]==expected_masks[1]);
    CHECK((masks[0]&masks[1])==0);CHECK((masks[0]|masks[1])==0xffffffu);
    CHECK(roles[0]==8&&roles[1]==8&&roles[2]==8);
    CHECK(ROLES*STEPS==24);CHECK(ROLES*STEPS+LOCKS==26);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostPthreadSpinlocksExecuted\":false,\"expectedSlotCounts\":",assertions);
    vec(counts,LOCKS);printf(",\"expectedSlotSums\":");vec(sums,LOCKS);printf(",\"expectedSlotMasks\":");vec(masks,LOCKS);printf(",\"expectedRoleWrites\":");vec(roles,ROLES);
    printf(",\"expectedInitializations\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedLockCalls\":24,\"expectedTrylockCalls\":2,\"expectedUnlockCalls\":26,\"expectedGuardChecks\":26,\"expectedIdentityChecks\":3,\"expectedDestroys\":2,\"expectedLedgerEntries\":24}\n");
    return 0;
}
static void *worker(void *arg){
    Work *w=arg;
    if((pthread_equal(pthread_self(),w->parent)!=0)!=(w->role==0)){w->error=1;return w;}
    w->identity=1;
    for(unsigned s=0;s<STEPS;s++){
        Slot *slot=&w->slots[s%LOCKS];
        if(pthread_spin_lock(&slot->lock)!=0){w->error=1;break;}
        w->acquires++;
        if(atomic_exchange_explicit(&slot->inside,1,memory_order_acq_rel)!=0){
            w->error=1;
        }else{
            w->guard_checks++;
            if(slot->count>=CAPACITY)w->error=1;
            else slot->ledger[slot->count++]=token(w->role,s);
            atomic_store_explicit(&slot->inside,0,memory_order_release);
        }
        if(pthread_spin_unlock(&slot->lock)!=0){w->error=1;break;}
        w->releases++;
        if(w->error)break;
    }
    return w;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostPthreadSpinlocksVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_pthread_spinlocks_blocked\"}\n",s);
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
    Slot slots[LOCKS]={0};
    Work w[ROLES]={0};pthread_t t[ROLES-1],parent=pthread_self();
    unsigned init=0,creates=0,joins=0,locks=0,tries=0,unlocks=0,guards=0,identities=0,destroys=0,entries=0;
    unsigned counts[LOCKS]={0},sums[LOCKS]={0},masks[LOCKS]={0},roles[ROLES]={0};
    const char *failure=NULL;
    for(unsigned k=0;k<LOCKS;k++){
        atomic_init(&slots[k].inside,0);
        if(pthread_spin_init(&slots[k].lock,PTHREAD_PROCESS_PRIVATE)!=0){failure="spin_init";break;}
        init++;
    }
    if(!failure){
        for(unsigned r=0;r<ROLES;r++){w[r].role=r;w[r].parent=parent;w[r].slots=slots;}
        for(unsigned r=1;r<ROLES;r++){
            if(pthread_create(&t[r-1],NULL,worker,&w[r])!=0){failure="create";break;}
            creates++;
        }
        if(!failure)worker(&w[0]);
        for(unsigned r=1;r<=creates;r++){
            void *ret=NULL;
            if(pthread_join(t[r-1],&ret)!=0)return fail("join");
            joins++;
            if(ret!=&w[r])failure="join_identity";
        }
        if(!failure)for(unsigned r=0;r<ROLES;r++){
            if(w[r].error||w[r].acquires!=STEPS||w[r].releases!=STEPS||w[r].guard_checks!=STEPS||w[r].identity!=1){failure="worker_oracle";break;}
            locks+=w[r].acquires;unlocks+=w[r].releases;guards+=w[r].guard_checks;identities+=w[r].identity;
        }
    }
    if(!failure)for(unsigned k=0;k<LOCKS;k++){
        Slot *slot=&slots[k];
        if(pthread_spin_trylock(&slot->lock)!=0){failure="trylock_after_join";break;}
        tries++;
        if(atomic_exchange_explicit(&slot->inside,1,memory_order_acq_rel)!=0)failure="post_join_guard";
        else{
            guards++;counts[k]=slot->count;
            if(counts[k]!=CAPACITY)failure="ledger_count";
            else for(unsigned i=0;i<counts[k];i++){
                unsigned r=0,s=0,v=slot->ledger[i];
                if(!decode(v,&r,&s)||s%LOCKS!=k){failure="ledger_token";break;}
                unsigned bit=1u<<(r*STEPS+s);
                if(masks[k]&bit){failure="ledger_duplicate";break;}
                masks[k]|=bit;sums[k]+=v;roles[r]++;entries++;
            }
            if(!failure&&(sums[k]!=expected_sums[k]||masks[k]!=expected_masks[k]))failure="ledger_coverage";
            atomic_store_explicit(&slot->inside,0,memory_order_release);
        }
        if(pthread_spin_unlock(&slot->lock)!=0)return fail("final_unlock");
        unlocks++;
        if(failure)break;
    }
    for(unsigned k=0;k<init;k++){
        if(pthread_spin_destroy(&slots[k].lock)!=0)return fail("spin_destroy");
        destroys++;
    }
    if(failure)return fail(failure);
    if(init!=2||creates!=2||joins!=2||locks!=24||tries!=2||unlocks!=26||guards!=26||identities!=3||destroys!=2||entries!=24||roles[0]!=8||roles[1]!=8||roles[2]!=8)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pthread_spinlocks\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,revision);
    printf("\"observedSlotCounts\":");vec(counts,LOCKS);printf(",\n\"observedSlotSums\":");vec(sums,LOCKS);printf(",\n\"observedSlotMasks\":");vec(masks,LOCKS);printf(",\n\"observedRoleWrites\":");vec(roles,ROLES);printf(",\n");
    printf("\"initializations\":%u,\"creates\":%u,\"joins\":%u,\"lockCalls\":%u,\"trylockCalls\":%u,\"unlockCalls\":%u,\"guardChecks\":%u,\"identityChecks\":%u,\"destroys\":%u,\"ledgerEntries\":%u,\n",init,creates,joins,locks,tries,unlocks,guards,identities,destroys,entries);
    printf("\"hostPthreadSpinlocksVerified\":true,\"privateSpinlocksVerified\":true,\"positiveAcquisitionVerified\":true,\"postJoinTrylockVerified\":true,\"ledgerCoverageVerified\":true,\"exclusiveEntryGuardPassed\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidPthreadSpinlocksExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"contentionProven\":false,\"fairnessTested\":false,\"busyTrylockTested\":false,\"processSharedTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\"ledgerOrderRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pthread_spinlocks_oracle_pass\"\n}\n");
    return 0;
}
