#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <fnmatch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, PASSES=2, BUF=48 };
struct lab_pattern_fixture {
    const char *pattern,*subject;
    int flags[PASSES],expected[PASSES];
};
static const struct lab_pattern_fixture cases[CASES]={
    {"dir/*","dir/a/b",{0,FNM_PATHNAME},{0,1}},
    {"*",".hidden",{0,FNM_PERIOD},{0,1}},
    {"dir/*","dir/.hidden",{FNM_PATHNAME,FNM_PATHNAME|FNM_PERIOD},{0,1}},
    {"file\\?.txt","file?.txt",{0,FNM_NOESCAPE},{0,1}},
    {"a?c","a/c",{0,FNM_PATHNAME},{0,1}},
    {"dir/.[ab]","dir/.a",{FNM_PATHNAME,FNM_PATHNAME|FNM_PERIOD},{0,0}}
};
struct lab_pattern_role {
    int index;
    pthread_t self;
    int order[PHASES][PASSES][CASES],results[PHASES][PASSES][CASES];
    int calls,matches,nonmatches,input_checks,preservation_checks,waits,serial,identities;
};
static struct lab_pattern_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_pattern_match_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int pass,int j){
    int offset=r+2*g+pass;
    return (offset+(pass==0?j:CASES-1-j))%CASES;
}
static void rendezvous(struct lab_pattern_role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_pattern_role *p,const pthread_t *ids){
    p->self=pthread_self();
    for(int g=0;g<PHASES;++g){
        char patterns[CASES][BUF],subjects[CASES][BUF],saved_patterns[CASES][BUF],saved_subjects[CASES][BUF];
        for(int k=0;k<CASES;++k){
            ck(strlen(cases[k].pattern)<BUF&&strlen(cases[k].subject)<BUF,"fixture_length");
            memset(patterns[k],0x5a,BUF);memset(subjects[k],0x5a,BUF);
            strcpy(patterns[k],cases[k].pattern);strcpy(subjects[k],cases[k].subject);
        }
        memcpy(saved_patterns,patterns,sizeof patterns);memcpy(saved_subjects,subjects,sizeof subjects);
        for(int pass=0;pass<PASSES;++pass){
            rendezvous(p);
            for(int j=0;j<CASES;++j){
                int k=choose(p->index,g,pass,j);
                p->order[g][pass][j]=k;
                int result=fnmatch(patterns[k],subjects[k],cases[k].flags[pass]);
                ++p->calls;
                ck(result==0||result==FNM_NOMATCH,"normal_match_result");
                int normalized=result==0?0:1;
                ck(normalized==cases[k].expected[pass],"flag_result");
                p->results[g][pass][j]=normalized;
                if(normalized==0)++p->matches;else ++p->nonmatches;
                ck(memcmp(patterns[k],saved_patterns[k],BUF)==0&&memcmp(subjects[k],saved_subjects[k],BUF)==0,"input_unchanged");
                ++p->input_checks;
            }
            rendezvous(p);
            for(int k=0;k<CASES;++k){
                ck(memcmp(patterns[k],saved_patterns[k],BUF)==0&&memcmp(subjects[k],saved_subjects[k],BUF)==0,"rendezvous_input_preservation");++p->preservation_checks;
            }
            if(ids!=NULL&&g==0&&pass==0){
                for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
            }
        }
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int result){
    printf("\"%s%sRows\":[",observed?"observed":"expected",result?"Result":"Order");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g){
            printf("%s[",g?",":"");
            for(int pass=0;pass<PASSES;++pass){
                printf("%s[",pass?",":"");
                for(int j=0;j<CASES;++j){
                    int k=choose(r,g,pass,j);
                    int v=observed?(result?roles[r].results[g][pass][j]:roles[r].order[g][pass][j]):(result?cases[k].expected[pass]:k);
                    printf("%s%d",j?",":"",v);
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
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(cases[0].flags[1]==FNM_PATHNAME&&cases[0].expected[1]==1);
    REF(cases[1].flags[1]==FNM_PERIOD&&cases[1].expected[1]==1);
    REF(cases[2].flags[1]==(FNM_PATHNAME|FNM_PERIOD)&&cases[2].expected[1]==1);
    REF(cases[3].flags[1]==FNM_NOESCAPE&&cases[3].expected[1]==1);
    REF(cases[4].flags[1]==FNM_PATHNAME&&cases[4].expected[1]==1);
    REF(cases[5].flags[1]==(FNM_PATHNAME|FNM_PERIOD)&&cases[5].expected[1]==0);
    REF(choose(0,0,0,0)==0&&choose(0,0,0,5)==5);
    REF(choose(0,0,1,0)==0&&choose(0,0,1,5)==1);
    REF(ROLES*PHASES*PASSES*CASES==72);
    REF(ROLES*PHASES*(CASES+1)==42);
    REF(ROLES*PHASES*(CASES-1)==30);
    REF(ROLES*PHASES*PASSES*2==24);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostPatternMatchExecuted\":false,",n);
    print_rows(0,0);print_rows(0,1);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedCalls\":72,\"expectedMatches\":42,\"expectedNonmatches\":30,\"expectedInputChecks\":72,\"expectedPreservationChecks\":72,\"expectedWaits\":24,\"expectedSerialReturns\":8,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
    struct lab_pattern_role t={0};
    for(int r=0;r<ROLES;++r){
        struct lab_pattern_role *p=&roles[r];
        t.calls+=p->calls;t.matches+=p->matches;t.nonmatches+=p->nonmatches;t.input_checks+=p->input_checks;t.preservation_checks+=p->preservation_checks;t.waits+=p->waits;t.serial+=p->serial;t.identities+=p->identities;
    }
    ck(creates==2&&joins==2&&destroys==1&&t.identities==2,"lifecycle_counts");
    ck(t.calls==72&&t.matches==42&&t.nonmatches==30&&t.input_checks==72&&t.preservation_checks==72&&t.waits==24&&t.serial==8,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_pattern_match\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_rows(1,0);putchar('\n');print_rows(1,1);putchar('\n');
    printf("\"creates\":%d,\"joins\":%d,\"calls\":%d,\"matches\":%d,\"nonmatches\":%d,\"inputChecks\":%d,\"preservationChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.calls,t.matches,t.nonmatches,t.input_checks,t.preservation_checks,t.waits,t.serial,t.identities,destroys);
    puts("\"hostPatternMatchVerified\":true,\"pathnameFlagVerified\":true,\"periodFlagVerified\":true,\"noescapeFlagVerified\":true,\"explicitLeadingPeriodVerified\":true,\"normalNonmatchesVerified\":true,\"ownedInputsPreserved\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidPatternMatchExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"filesystemLookupUsed\":false,\"globExpansionUsed\":false,\"invalidPatternTested\":false,\"globalLocaleMutationUsed\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_pattern_match_oracle_pass\"\n}");
    return 0;
}
