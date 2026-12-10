#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, CONTEXTS=2, TOKENS=3, PHASES=4 };
struct role {
    int index;
    pthread_t self;
    char buffers[CONTEXTS][40];
    char *saved[CONTEXTS];
    int values[CONTEXTS][TOKENS],orders[PHASES],exhausted[CONTEXTS];
    int contexts,initial,continuations,tokens,bytes,checks,exhaustions,waits,serial,identities;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static const char *const first_delim[CONTEXTS]={",:","|/"};
static const char *const next_delim[CONTEXTS]={";","+"};
static int expected(int r,int c,int g){return 100*(r+1)+3*c+g+1;}
static int first_context(int r,int g){return (r+g)%CONTEXTS;}
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_thread_tokenize_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static void rendezvous(struct role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void init_contexts(struct role *p){
    int r=p->index;
    int n=snprintf(p->buffers[0],sizeof p->buffers[0],",,%d:%d;;%d;;",expected(r,0,0),expected(r,0,1),expected(r,0,2));
    ck(n>0&&(size_t)n<sizeof p->buffers[0],"buffer_a");
    n=snprintf(p->buffers[1],sizeof p->buffers[1],"||%d/%d++%d++",expected(r,1,0),expected(r,1,1),expected(r,1,2));
    ck(n>0&&(size_t)n<sizeof p->buffers[1],"buffer_b");
    for(int c=0;c<CONTEXTS;++c){p->saved[c]=NULL;++p->contexts;}
}
static void consume(struct role *p,int c,int g){
    char *token;
    if(g==0){
        token=strtok_r(p->buffers[c],first_delim[c],&p->saved[c]);++p->initial;
    }else{
        token=strtok_r(NULL,next_delim[c],&p->saved[c]);++p->continuations;
    }
    if(g==TOKENS){
        ck(token==NULL,"exhausted");
        p->exhausted[c]=1;++p->exhaustions;
        return;
    }
    ck(token!=NULL,"present");
    size_t len=strlen(token);
    ck(len==3,"token_length");
    int v=0;
    for(size_t i=0;i<len;++i){
        ck(token[i]>='0'&&token[i]<='9',"digit");
        v=v*10+(token[i]-'0');
    }
    ck(v==expected(p->index,c,g),"exact_token");
    p->values[c][g]=v;
    ++p->tokens;++p->checks;p->bytes+=(int)len;
}
static void run_role(struct role *p,const pthread_t *ids){
    p->self=pthread_self();
    init_contexts(p);
    for(int g=0;g<PHASES;++g){
        rendezvous(p);
        int first=first_context(p->index,g);
        p->orders[g]=first;
        consume(p,first,g);
        consume(p,1-first,g);
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(expected(0,0,0)==101&&expected(0,0,2)==103);
    REF(expected(0,1,0)==104&&expected(0,1,2)==106);
    REF(expected(1,0,0)==201&&expected(1,1,2)==206);
    REF(expected(2,0,0)==301&&expected(2,1,2)==306);
    REF(first_context(0,0)==0&&first_context(0,1)==1);
    REF(first_context(1,0)==1&&first_context(1,1)==0);
    REF(first_context(2,2)==0&&first_context(2,3)==1);
    REF(ROLES*CONTEXTS==6);
    REF(ROLES*CONTEXTS*TOKENS==18);
    REF(ROLES*CONTEXTS*PHASES==24);
    REF(ROLES*CONTEXTS*TOKENS*3==54);
    REF(ROLES*PHASES*2==24);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostThreadTokenizeExecuted\":false,\"expectedTokenRows\":[[[101,102,103],[104,105,106]],[[201,202,203],[204,205,206]],[[301,302,303],[304,305,306]]],\"expectedOrderRows\":[[0,1,0,1],[1,0,1,0],[0,1,0,1]],\"expectedExhaustedRows\":[[1,1],[1,1],[1,1]],\"expectedCreates\":2,\"expectedJoins\":2,\"expectedContexts\":6,\"expectedInitialCalls\":6,\"expectedContinuationCalls\":18,\"expectedTokens\":18,\"expectedTokenBytes\":54,\"expectedExactChecks\":18,\"expectedExhaustionChecks\":6,\"expectedWaits\":24,\"expectedSerialReturns\":8,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}\n",n);
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,destroys=0;
    pthread_t ids[ROLES-1];
    for(int i=0;i<ROLES;++i)roles[i].index=i;
    for(int i=0;i<ROLES-1;++i){ck(pthread_create(&ids[i],NULL,worker,&roles[i+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int i=0;i<ROLES-1;++i){void *ret=NULL;ck(pthread_join(ids[i],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    int contexts=0,initial=0,continuations=0,tokens=0,bytes=0,checks=0,exhaustions=0,waits=0,serial=0,identities=0;
    for(int i=0;i<ROLES;++i){
        struct role *p=&roles[i];
        contexts+=p->contexts;initial+=p->initial;continuations+=p->continuations;tokens+=p->tokens;bytes+=p->bytes;checks+=p->checks;
        exhaustions+=p->exhaustions;waits+=p->waits;serial+=p->serial;identities+=p->identities;
        for(int g=0;g<PHASES;++g)ck(p->orders[g]==first_context(i,g),"order");
        for(int c=0;c<CONTEXTS;++c){
            ck(p->exhausted[c]==1,"exhaustion_row");
            for(int g=0;g<TOKENS;++g)ck(p->values[c][g]==expected(i,c,g),"token_row");
        }
    }
    ck(creates==2&&joins==2&&destroys==1&&identities==2,"lifecycle_counts");
    ck(contexts==6&&initial==6&&continuations==18&&tokens==18&&bytes==54&&checks==18&&exhaustions==6&&waits==24&&serial==8,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_tokenize\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    printf("\"observedTokenRows\":[");
    for(int i=0;i<ROLES;++i){
        struct role *p=&roles[i];
        printf("%s[[%d,%d,%d],[%d,%d,%d]]",i?",":"",p->values[0][0],p->values[0][1],p->values[0][2],p->values[1][0],p->values[1][1],p->values[1][2]);
    }
    puts("],");
    printf("\"observedOrderRows\":[");
    for(int i=0;i<ROLES;++i)printf("%s[%d,%d,%d,%d]",i?",":"",roles[i].orders[0],roles[i].orders[1],roles[i].orders[2],roles[i].orders[3]);
    puts("],");
    printf("\"observedExhaustedRows\":[");
    for(int i=0;i<ROLES;++i)printf("%s[%d,%d]",i?",":"",roles[i].exhausted[0],roles[i].exhausted[1]);
    puts("],");
    printf("\"creates\":%d,\"joins\":%d,\"contexts\":%d,\"initialCalls\":%d,\"continuationCalls\":%d,\"tokens\":%d,\"tokenBytes\":%d,\"exactChecks\":%d,\"exhaustionChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,contexts,initial,continuations,tokens,bytes,checks,exhaustions,waits,serial,identities,destroys);
    puts("\"hostThreadTokenizeVerified\":true,\"perThreadAndContextIsolationVerified\":true,\"interleavedContinuationVerified\":true,\"delimiterChangesVerified\":true,\"repeatedDelimiterSkippingVerified\":true,\"exhaustionVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidThreadTokenizeExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"nonReentrantTokenizerTested\":false,\"sharedBufferMutationTested\":false,\"invalidArgumentsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_tokenize_oracle_pass\"\n}");
    return 0;
}
