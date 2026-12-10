#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=3, V4=4, V6=16, TEXT=46 };
struct lab_addr_fixture {
    const char *input4,*input6,*output6;
    unsigned char bytes4[V4],bytes6[V6];
};
static const struct lab_addr_fixture fixtures[3]={
    {"192.0.2.17","2001:0DB8:0000:0000:0000:0000:0000:0001","2001:db8::1",
     {192,0,2,17},{0x20,0x01,0x0d,0xb8,0,0,0,0,0,0,0,0,0,0,0,1}},
    {"198.51.100.42","2001:db8:0:2:0:0:0:abcd","2001:db8:0:2::abcd",
     {198,51,100,42},{0x20,0x01,0x0d,0xb8,0,0,0,2,0,0,0,0,0,0,0xab,0xcd}},
    {"203.0.113.255","2001:db8:1234:5678:9abc:def0:0:42","2001:db8:1234:5678:9abc:def0:0:42",
     {203,0,113,255},{0x20,0x01,0x0d,0xb8,0x12,0x34,0x56,0x78,0x9a,0xbc,0xde,0xf0,0,0,0,0x42}}
};
struct lab_addr_role {
    int index;
    pthread_t self;
    int rows[PHASES];
    unsigned char packed4[PHASES][V4],packed6[PHASES][V6];
    int parse_calls,format_calls,reparse_calls,packed_checks,preservation_checks,text_checks,roundtrip_checks,guard_checks,waits,serial,identities;
};
static struct lab_addr_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_address_codec_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g){return (r+g)%3;}
static void rendezvous(struct lab_addr_role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_addr_role *p,const pthread_t *ids){
    p->self=pthread_self();
    for(int g=0;g<PHASES;++g){
        int k=choose(p->index,g);
        const struct lab_addr_fixture *f=&fixtures[k];
        struct in_addr a4,b4;
        struct in6_addr a6,b6;
        char text4[TEXT+1],text6[TEXT+1];
        p->rows[g]=k;
        memset(text4,0x5a,sizeof text4);memset(text6,0x5a,sizeof text6);
        ck(inet_pton(AF_INET,f->input4,&a4)==1,"parse_v4");++p->parse_calls;
        ck(inet_pton(AF_INET6,f->input6,&a6)==1,"parse_v6");++p->parse_calls;
        ck(memcmp(&a4,f->bytes4,V4)==0,"packed_v4");++p->packed_checks;
        ck(memcmp(&a6,f->bytes6,V6)==0,"packed_v6");++p->packed_checks;
        memcpy(p->packed4[g],&a4,V4);memcpy(p->packed6[g],&a6,V6);
        rendezvous(p);
        ck(memcmp(&a4,p->packed4[g],V4)==0,"preserve_v4");++p->preservation_checks;
        ck(memcmp(&a6,p->packed6[g],V6)==0,"preserve_v6");++p->preservation_checks;
        ck(inet_ntop(AF_INET,&a4,text4,TEXT)==text4,"format_v4");++p->format_calls;
        ck(inet_ntop(AF_INET6,&a6,text6,TEXT)==text6,"format_v6");++p->format_calls;
        ck(strcmp(text4,f->input4)==0,"text_v4");++p->text_checks;
        ck(strcmp(text6,f->output6)==0,"text_v6");++p->text_checks;
        ck(text4[TEXT]=='Z',"guard_v4");++p->guard_checks;
        ck(text6[TEXT]=='Z',"guard_v6");++p->guard_checks;
        ck(inet_pton(AF_INET,text4,&b4)==1,"reparse_v4");++p->reparse_calls;
        ck(inet_pton(AF_INET6,text6,&b6)==1,"reparse_v6");++p->reparse_calls;
        ck(memcmp(&a4,&b4,V4)==0,"roundtrip_v4");++p->roundtrip_checks;
        ck(memcmp(&a6,&b6,V6)==0,"roundtrip_v6");++p->roundtrip_checks;
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int version){
    const char *name=version==0?"FixtureRows":version==4?"V4Rows":"V6Rows";
    printf("\"%s%s\":[",observed?"observed":"expected",name);
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g){
            if(g)putchar(',');
            int k=choose(r,g);
            if(version==0){printf("%d",observed?roles[r].rows[g]:k);continue;}
            const unsigned char *v=observed?(version==4?roles[r].packed4[g]:roles[r].packed6[g]):(version==4?fixtures[k].bytes4:fixtures[k].bytes6);
            putchar('[');
            for(int j=0;j<(version==4?V4:V6);++j)printf("%s%u",j?",":"",(unsigned)v[j]);
            putchar(']');
        }
        putchar(']');
    }
    printf("],");
}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(fixtures[0].bytes4[0]==192&&fixtures[0].bytes4[3]==17);
    REF(fixtures[1].bytes4[0]==198&&fixtures[1].bytes4[3]==42);
    REF(fixtures[2].bytes4[0]==203&&fixtures[2].bytes4[3]==255);
    REF(fixtures[0].bytes6[0]==0x20&&fixtures[0].bytes6[15]==1);
    REF(fixtures[1].bytes6[7]==2&&fixtures[1].bytes6[14]==0xab&&fixtures[1].bytes6[15]==0xcd);
    REF(fixtures[2].bytes6[12]==0&&fixtures[2].bytes6[15]==0x42);
    REF(choose(0,0)==0&&choose(1,0)==1&&choose(2,0)==2);
    REF(choose(2,2)==1);
    REF(ROLES*PHASES*2==18);
    REF(ROLES*PHASES*(V4+V6)==180);
    REF(TEXT>=INET6_ADDRSTRLEN);
    REF(strcmp(fixtures[0].input6,fixtures[0].output6)!=0);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostAddressCodecExecuted\":false,",n);
    print_rows(0,0);print_rows(0,4);print_rows(0,6);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedParseCalls\":18,\"expectedFormatCalls\":18,\"expectedReparseCalls\":18,\"expectedPackedChecks\":18,\"expectedPreservationChecks\":18,\"expectedTextChecks\":18,\"expectedRoundtripChecks\":18,\"expectedGuardChecks\":18,\"expectedWaits\":18,\"expectedSerialReturns\":6,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&sizeof(struct in_addr)==V4&&sizeof(struct in6_addr)==V6,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,destroys=0;
    pthread_t ids[ROLES-1];
    for(int r=0;r<ROLES;++r)roles[r].index=r;
    for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    struct lab_addr_role t={0};
    for(int r=0;r<ROLES;++r){
        struct lab_addr_role *p=&roles[r];
        t.parse_calls+=p->parse_calls;t.format_calls+=p->format_calls;t.reparse_calls+=p->reparse_calls;
        t.packed_checks+=p->packed_checks;t.preservation_checks+=p->preservation_checks;t.text_checks+=p->text_checks;
        t.roundtrip_checks+=p->roundtrip_checks;t.guard_checks+=p->guard_checks;t.waits+=p->waits;t.serial+=p->serial;t.identities+=p->identities;
    }
    ck(creates==2&&joins==2&&destroys==1&&t.identities==2,"lifecycle_counts");
    ck(t.parse_calls==18&&t.format_calls==18&&t.reparse_calls==18&&t.packed_checks==18&&t.preservation_checks==18&&t.text_checks==18&&t.roundtrip_checks==18&&t.guard_checks==18&&t.waits==18&&t.serial==6,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_address_codec\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_rows(1,0);putchar('\n');print_rows(1,4);putchar('\n');print_rows(1,6);putchar('\n');
    printf("\"creates\":%d,\"joins\":%d,\"parseCalls\":%d,\"formatCalls\":%d,\"reparseCalls\":%d,\"packedChecks\":%d,\"preservationChecks\":%d,\"textChecks\":%d,\"roundtripChecks\":%d,\"guardChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.parse_calls,t.format_calls,t.reparse_calls,t.packed_checks,t.preservation_checks,t.text_checks,t.roundtrip_checks,t.guard_checks,t.waits,t.serial,t.identities,destroys);
    puts("\"hostAddressCodecVerified\":true,\"ownedBufferIsolationVerified\":true,\"networkByteOrderVerified\":true,\"validTextRoundtripsVerified\":true,\"fixedDocumentationFixturesOnly\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidAddressCodecExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"socketCreated\":false,\"dnsUsed\":false,\"networkTransportTested\":false,\"invalidInputTested\":false,\"shortBufferTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_address_codec_oracle_pass\"\n}");
    return 0;
}
