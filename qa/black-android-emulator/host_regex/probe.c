#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CONTEXTS=2, PASSES=2, GROUPS=5, TEXT=32 };
static const char *const patterns[CONTEXTS]={
    "^([A-Z]{2})-([0-9]{3})(:([a-z]{2}))?$",
    "^([a-z]{2})=([0-9]{2})(/([A-Z]{2}))?$"
};
struct lab_regex_role {
    int index;
    pthread_t self;
    int spans[PHASES][PASSES][CONTEXTS][GROUPS][2];
    int compiles,group_counts,executions,span_checks,absent_checks,present_checks,preservation_checks,frees,waits,serial,identities;
};
static struct lab_regex_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_regex_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int optional(int r,int g,int pass,int c){return (r+g+pass+c)%2==0;}
static int prefix_len(int c){return c==0?6:5;}
static void expected_span(int c,int present,int group,int *start,int *end){
    const int prefix=prefix_len(c);
    switch(group){
    case 0:*start=0;*end=prefix+3*present;break;
    case 1:*start=0;*end=2;break;
    case 2:*start=3;*end=prefix;break;
    case 3:*start=present?prefix:-1;*end=present?prefix+3:-1;break;
    default:*start=present?prefix+1:-1;*end=present?prefix+3:-1;break;
    }
}
static void make_text(char text[TEXT],int r,int g,int pass,int c){
    int n;
    if(c==0)n=snprintf(text,TEXT,"%c%c-%03d%s",'A'+r,'D'+g,100+r*20+g*4+pass,optional(r,g,pass,c)?":xy":"");
    else n=snprintf(text,TEXT,"%c%c=%02d%s",'a'+r,'d'+g,10+r*20+g*4+pass,optional(r,g,pass,c)?"/XY":"");
    ck(n==prefix_len(c)+3*optional(r,g,pass,c)&&n<TEXT,"fixture_text");
}
static void rendezvous(struct lab_regex_role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_regex_role *p,const pthread_t *ids){
    p->self=pthread_self();
    for(int g=0;g<PHASES;++g){
        regex_t re[CONTEXTS];
        regmatch_t matches[PASSES][CONTEXTS][GROUPS];
        for(int c=0;c<CONTEXTS;++c){
            ck(regcomp(&re[c],patterns[c],REG_EXTENDED)==0,"compile");++p->compiles;
            ck(re[c].re_nsub==GROUPS-1,"subexpression_count");++p->group_counts;
        }
        for(int pass=0;pass<PASSES;++pass){
            rendezvous(p);
            int first=(p->index+g+pass)%CONTEXTS;
            for(int j=0;j<CONTEXTS;++j){
                int c=(first+j)%CONTEXTS;
                char text[TEXT];
                make_text(text,p->index,g,pass,c);
                for(int k=0;k<GROUPS;++k)matches[pass][c][k]=(regmatch_t){-9,-9};
                ck(regexec(&re[c],text,GROUPS,matches[pass][c],0)==0,"execute");++p->executions;
                for(int k=0;k<GROUPS;++k){
                    int start,end;
                    expected_span(c,optional(p->index,g,pass,c),k,&start,&end);
                    regmatch_t m=matches[pass][c][k];
                    ck(m.rm_so==start&&m.rm_eo==end,"exact_capture");
                    p->spans[g][pass][c][k][0]=(int)m.rm_so;
                    p->spans[g][pass][c][k][1]=(int)m.rm_eo;
                    ++p->span_checks;
                    if(start<0)++p->absent_checks;else ++p->present_checks;
                }
            }
            rendezvous(p);
            if(pass==1){
                for(int c=0;c<CONTEXTS;++c)for(int k=0;k<GROUPS;++k){
                    regmatch_t m=matches[0][c][k];
                    ck(m.rm_so==p->spans[g][0][c][k][0]&&m.rm_eo==p->spans[g][0][c][k][1],"preserve_first_pass");++p->preservation_checks;
                }
                if(ids!=NULL&&g==0){
                    for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
                }
            }
        }
        for(int c=0;c<CONTEXTS;++c){regfree(&re[c]);++p->frees;}
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed){
    printf("\"%sSpanRows\":[",observed?"observed":"expected");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g){
            printf("%s[",g?",":"");
            for(int pass=0;pass<PASSES;++pass){
                printf("%s[",pass?",":"");
                for(int c=0;c<CONTEXTS;++c){
                    printf("%s[",c?",":"");
                    for(int k=0;k<GROUPS;++k){
                        int start,end;
                        if(observed){start=roles[r].spans[g][pass][c][k][0];end=roles[r].spans[g][pass][c][k][1];}
                        else expected_span(c,optional(r,g,pass,c),k,&start,&end);
                        printf("%s[%d,%d]",k?",":"",start,end);
                    }
                    putchar(']');
                }
                putchar(']');
            }
            putchar(']');
        }
        putchar(']');
    }
    printf("],");
}
static int selftest(void){
    int n=0,start,end;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(optional(0,0,0,0)==1&&optional(0,0,0,1)==0);
    REF(optional(0,0,1,0)==0&&optional(0,0,1,1)==1);
    REF(optional(1,0,0,0)==0&&optional(1,1,0,0)==1);
    expected_span(0,1,0,&start,&end);REF(start==0&&end==9);
    expected_span(1,0,0,&start,&end);REF(start==0&&end==5);
    expected_span(0,1,2,&start,&end);REF(start==3&&end==6);
    expected_span(1,1,4,&start,&end);REF(start==6&&end==8);
    expected_span(0,0,3,&start,&end);REF(start==-1&&end==-1);
    REF(ROLES*PHASES*CONTEXTS==12);
    REF(ROLES*PHASES*CONTEXTS*PASSES==24);
    REF(ROLES*PHASES*CONTEXTS*PASSES*GROUPS==120);
    REF(ROLES*PHASES*CONTEXTS*GROUPS==60);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostRegexExecuted\":false,",n);
    print_rows(0);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedCompiles\":12,\"expectedGroupCounts\":12,\"expectedExecutions\":24,\"expectedSpanChecks\":120,\"expectedAbsentChecks\":24,\"expectedPresentChecks\":96,\"expectedPreservationChecks\":60,\"expectedFrees\":12,\"expectedWaits\":24,\"expectedSerialReturns\":8,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
    for(int r=0;r<ROLES;++r)roles[r].index=r;
    for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    struct lab_regex_role t={0};
    for(int r=0;r<ROLES;++r){
        struct lab_regex_role *p=&roles[r];
        t.compiles+=p->compiles;t.group_counts+=p->group_counts;t.executions+=p->executions;t.span_checks+=p->span_checks;
        t.absent_checks+=p->absent_checks;t.present_checks+=p->present_checks;t.preservation_checks+=p->preservation_checks;t.frees+=p->frees;
        t.waits+=p->waits;t.serial+=p->serial;t.identities+=p->identities;
    }
    ck(creates==2&&joins==2&&destroys==1&&t.identities==2,"lifecycle_counts");
    ck(t.compiles==12&&t.group_counts==12&&t.executions==24&&t.span_checks==120&&t.absent_checks==24&&t.present_checks==96&&t.preservation_checks==60&&t.frees==12&&t.waits==24&&t.serial==8,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_regex\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_rows(1);putchar('\n');
    printf("\"creates\":%d,\"joins\":%d,\"compiles\":%d,\"groupCounts\":%d,\"executions\":%d,\"spanChecks\":%d,\"absentChecks\":%d,\"presentChecks\":%d,\"preservationChecks\":%d,\"frees\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.compiles,t.group_counts,t.executions,t.span_checks,t.absent_checks,t.present_checks,t.preservation_checks,t.frees,t.waits,t.serial,t.identities,destroys);
    puts("\"hostRegexVerified\":true,\"ownedRegexIsolationVerified\":true,\"positiveMatchesVerified\":true,\"captureOffsetsVerified\":true,\"optionalCaptureAbsenceVerified\":true,\"reuseAndPriorOutputPreservationVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidRegexExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"nonmatchingInputTested\":false,\"invalidPatternTested\":false,\"globalLocaleMutationUsed\":false,\"sharedRegexMutationTested\":false,\"allocationReclamationMeasured\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_regex_oracle_pass\"\n}");
    return 0;
}
