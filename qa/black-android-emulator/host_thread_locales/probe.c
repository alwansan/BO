#define _GNU_SOURCE
#include <pthread.h>
#include <locale.h>
#include <wchar.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
enum { WORKERS=2, PHASES=3, ROLES=3 };
/* 0: C; 1: C.UTF-8. Every role independently switches twice. */
static const unsigned modes[ROLES][PHASES]={{0,1,0},{1,0,1},{0,1,0}};
static const unsigned char sample[4]={0xe2,0x82,0xac,0};
typedef struct {
    pthread_barrier_t *gate;
    pthread_t parent;
    locale_t choices[2];
    unsigned role,observed[PHASES],decoded[PHASES],encoded[PHASES];
    unsigned switches,previous_checks,queries,waits,serial,restored,identity,error;
} Work;
static int barrier(pthread_barrier_t *g,Work *w){
    int rc=pthread_barrier_wait(g);
    if(rc!=0&&rc!=PTHREAD_BARRIER_SERIAL_THREAD)return 0;
    w->waits++;w->serial+=(rc==PTHREAD_BARRIER_SERIAL_THREAD);return 1;
}
static void vec(const unsigned *v,unsigned n){
    printf("[");for(unsigned i=0;i<n;i++)printf("%s%u",i?",":"",v[i]);printf("]");
}
static void rows(const unsigned *v,int type){
    printf("[");for(unsigned r=0;r<ROLES;r++){
        unsigned row[PHASES];
        for(unsigned g=0;g<PHASES;g++)row[g]=v?v[r*PHASES+g]:(type?1+2*modes[r][g]:modes[r][g]);
        if(r)printf(",");
        vec(row,PHASES);
    }printf("]");
}
static int fixture(void){
    unsigned assertions=0,ascii=0,utf=0,bytes=0;
    for(unsigned r=0;r<ROLES;r++)for(unsigned g=0;g<PHASES;g++){
        if(modes[r][g]>1)return 1;
        if(modes[r][g])utf++;else ascii++;
        bytes+=1+2*modes[r][g];
    }
#define CHECK(x) do{if(!(x))return 1;assertions++;}while(0)
    CHECK(ROLES==3);CHECK(WORKERS==2);CHECK(PHASES==3);
    CHECK(ascii==5);CHECK(utf==4);CHECK(bytes==17);
    CHECK(modes[0][0]!=modes[1][0]&&modes[1][0]!=modes[2][0]);
    CHECK(modes[0][1]!=modes[1][1]&&modes[1][1]!=modes[2][1]);
    CHECK(sample[0]==0xe2&&sample[1]==0x82&&sample[2]==0xac);
    CHECK((((sample[0]&15u)<<12)|((sample[1]&63u)<<6)|(sample[2]&63u))==0x20acu);
    CHECK(ROLES*(PHASES+1)==12);CHECK(ROLES*PHASES*2==18);
#undef CHECK
    printf("{\"fixtureAssertions\":%u,\"oracleSelfTestPassed\":true,\"hostThreadLocalesExecuted\":false,\"expectedLocaleRows\":",assertions);
    rows(NULL,0);printf(",\"expectedDecodeRows\":");rows(NULL,1);
    printf(",\"expectedEncodeRows\":");rows(NULL,1);
    printf(",\"expectedCreates\":2,\"expectedJoins\":2,\"expectedSwitches\":12,\"expectedPreviousChecks\":12,\"expectedLocaleQueries\":15,\"expectedConversions\":18,\"expectedDecodedBytes\":17,\"expectedEncodedBytes\":17,\"expectedBarrierWaits\":18,\"expectedSerialReturns\":6,\"expectedRestores\":3,\"expectedWorkerIdentityChecks\":2,\"expectedLocaleObjects\":3,\"expectedLocaleFrees\":3,\"expectedBarrierDestroys\":1}\n");
    return 0;
}
static int observe(Work *w,unsigned g,unsigned mode){
    locale_t active=uselocale((locale_t)0);w->queries++;
    if(active!=w->choices[mode]||(mode?MB_CUR_MAX<=1:MB_CUR_MAX!=1))return 0;
    w->observed[g]=mode;
    const char ascii[]="Q";
    const char *input=mode?(const char *)sample:ascii;
    size_t n=mode?3u:1u;
    wchar_t wc=0,want=mode?(wchar_t)0x20ac:L'Q';
    mbstate_t from={0},to={0};char out[MB_LEN_MAX]={0};
    size_t decoded=mbrtowc(&wc,input,n,&from);
    if(decoded!=n||wc!=want||!mbsinit(&from))return 0;
    w->decoded[g]=(unsigned)decoded;
    size_t encoded=wcrtomb(out,wc,&to);
    if(encoded!=n||memcmp(out,input,n)!=0||!mbsinit(&to))return 0;
    w->encoded[g]=(unsigned)encoded;
    return 1;
}
static void execute(Work *w){
    locale_t saved=uselocale((locale_t)0),previous=saved;
    w->queries++;
    if(saved==(locale_t)0)w->error=1;
    for(unsigned g=0;g<PHASES;g++){
        unsigned mode=modes[w->role][g];
        locale_t old=uselocale(w->choices[mode]);
        if(old==(locale_t)0)w->error=1;
        else{
            w->switches++;
            if(old!=previous)w->error=1;else w->previous_checks++;
            previous=w->choices[mode];
        }
        if(!barrier(w->gate,w))w->error=1;
        if(!observe(w,g,mode))w->error=1;
        if(!barrier(w->gate,w))w->error=1;
    }
    if(saved!=(locale_t)0){
        locale_t old=uselocale(saved);
        if(old==(locale_t)0)w->error=1;
        else{
            w->switches++;
            if(old!=previous)w->error=1;else w->previous_checks++;
        }
        locale_t now=uselocale((locale_t)0);w->queries++;
        if(now==saved)w->restored=1;else w->error=1;
    }
}
static void *worker(void *arg){
    Work *w=arg;
    w->identity=!pthread_equal(pthread_self(),w->parent);
    if(!w->identity)w->error=1;
    execute(w);return w;
}
static int valid_env(const char *s,int hex){
    if(!s||!*s)return 0;
    for(const char *p=s;*p;p++)if(!((*p>='0'&&*p<='9')||(hex&&*p>='a'&&*p<='f')))return 0;
    return hex?strlen(s)==40:strlen(s)<=32;
}
static int fail(const char *s){
    printf("{\"hostThreadLocalesVerified\":false,\"stage\":\"%s\",\"outcome\":\"host_thread_locales_blocked\"}\n",s);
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
    locale_t c=newlocale(LC_ALL_MASK,"C",(locale_t)0);
    if(!c)return fail("c_locale");
    locale_t utf=newlocale(LC_ALL_MASK,"C.UTF-8",(locale_t)0);
    if(!utf){freelocale(c);return fail("utf8_locale");}
    locale_t copy=duplocale(utf);
    if(!copy){freelocale(utf);freelocale(c);return fail("duplicate_locale");}
    pthread_barrier_t gate;
    if(pthread_barrier_init(&gate,NULL,ROLES)!=0)return fail("barrier_init");
    Work w[ROLES]={0};pthread_t parent=pthread_self(),t[WORKERS];
    unsigned creates=0,joins=0;
    for(unsigned r=0;r<ROLES;r++){
        w[r].role=r;w[r].parent=parent;w[r].gate=&gate;w[r].choices[0]=c;w[r].choices[1]=r==2?copy:utf;
        if(r>0){
            if(pthread_create(&t[r-1],NULL,worker,&w[r])!=0)return fail("create");
            creates++;
        }
    }
    execute(&w[0]);
    int ok=1;
    for(unsigned r=1;r<ROLES;r++){
        void *ret=NULL;
        if(pthread_join(t[r-1],&ret)!=0)return fail("join");
        joins++;
        if(ret!=&w[r]||w[r].identity!=1)ok=0;
    }
    if(pthread_barrier_destroy(&gate)!=0)return fail("barrier_destroy");
    unsigned observed[ROLES*PHASES]={0},decoded[ROLES*PHASES]={0},encoded[ROLES*PHASES]={0};
    unsigned switches=0,previous=0,queries=0,conversions=0,decbytes=0,encbytes=0,waits=0,serial=0,restores=0,identities=0;
    for(unsigned r=0;r<ROLES;r++){
        if(w[r].error||w[r].restored!=1)ok=0;
        for(unsigned g=0;g<PHASES;g++){
            unsigned i=r*PHASES+g,mode=modes[r][g],n=1+2*mode;
            observed[i]=w[r].observed[g];decoded[i]=w[r].decoded[g];encoded[i]=w[r].encoded[g];
            if(observed[i]!=mode||decoded[i]!=n||encoded[i]!=n)ok=0;
            if(decoded[i]&&encoded[i])conversions+=2;
            decbytes+=decoded[i];encbytes+=encoded[i];
        }
        switches+=w[r].switches;previous+=w[r].previous_checks;queries+=w[r].queries;
        waits+=w[r].waits;serial+=w[r].serial;restores+=w[r].restored;identities+=w[r].identity;
    }
    if(!ok)return fail("locale_oracle");
    freelocale(copy);freelocale(utf);freelocale(c);
    if(creates!=2||joins!=2||switches!=12||previous!=12||queries!=15||conversions!=18||
       decbytes!=17||encbytes!=17||waits!=18||serial!=6||restores!=3||identities!=2)return fail("accounting");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_locales\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,rev);
    printf("\"observedLocaleRows\":");rows(observed,0);printf(",\n\"observedDecodeRows\":");rows(decoded,1);printf(",\n\"observedEncodeRows\":");rows(encoded,1);printf(",\n");
    printf("\"creates\":%u,\"joins\":%u,\"switches\":%u,\"previousChecks\":%u,\"localeQueries\":%u,\"conversions\":%u,\"decodedBytes\":%u,\"encodedBytes\":%u,\"barrierWaits\":%u,\"serialReturns\":%u,\"restores\":%u,\"workerIdentityChecks\":%u,\"localeObjects\":3,\"localeFrees\":3,\"barrierDestroys\":1,\n",creates,joins,switches,previous,queries,conversions,decbytes,encbytes,waits,serial,restores,identities);
    printf("\"hostThreadLocalesVerified\":true,\"threadLocaleIsolationVerified\":true,\"validRoundTripsVerified\":true,\"duplicateLocaleUsed\":true,\"previousLocaleRestored\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,\n");
    printf("\"androidThreadLocalesExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,\n");
    printf("\"globalLocaleMutationUsed\":false,\"invalidSequencesTested\":false,\"otherLocalesTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,\"originalLocaleRetained\":false,\n");
    printf("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_locales_oracle_pass\"\n}\n");
    return 0;
}
