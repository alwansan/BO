#define _XOPEN_SOURCE 700
#include <pthread.h>
#include <locale.h>
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=3, CHARS=3, BUF=16 };
struct fixture { const char *bytes; wchar_t wide[4]; size_t length,first; };
static const struct fixture fixtures[3]={
    {"\x41\xe2\x82\xac\xc3\xa9",{0x41,0x20ac,0xe9,0},6,1},
    {"\xc2\xa2\x42\xe4\xb8\xad",{0xa2,0x42,0x4e2d,0},6,2},
    {"\xf0\x9f\x98\x80\x43\xce\xa9",{0x1f600,0x43,0x3a9,0},7,4}
};
struct role {
    int index;
    locale_t locale;
    pthread_t self;
    int fixture_rows[PHASES],first_rows[PHASES],byte_rows[PHASES];
    int decode_calls,encode_calls,decoded,encoded,cursors,states,guards,wide_matches,byte_matches,short_checks;
    int waits,serial,identities,locale_sets,locale_queries,locale_restores;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_thread_multibyte_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int select_fixture(int r,int g){return (r+g)%3;}
static void rendezvous(struct role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void check_state(struct role *p,const mbstate_t *s){
    ck(mbsinit(s)!=0,"initial_conversion_state");++p->states;
}
static void check_guard(struct role *p,int ok){
    ck(ok,"output_guard");++p->guards;
}
static void check_cursor(struct role *p,int ok){
    ck(ok,"source_cursor");++p->cursors;
}
static void run_role(struct role *p,const pthread_t *ids){
    p->self=pthread_self();
    locale_t old=uselocale(p->locale);
    ck(old!=(locale_t)0,"locale_select");++p->locale_sets;
    ck(uselocale((locale_t)0)==p->locale,"locale_query");++p->locale_queries;
    for(int g=0;g<PHASES;++g){
        int i=select_fixture(p->index,g);
        const struct fixture *f=&fixtures[i];
        p->fixture_rows[g]=i;
        wchar_t wide[5]={0x55,0x55,0x55,0x55,0x55};
        char out[BUF];memset(out,0x5a,sizeof out);
        mbstate_t dec={0},enc={0};
        const char *in=f->bytes;
        const wchar_t *win=f->wide;
        size_t got=mbsrtowcs(wide,&in,1,&dec);++p->decode_calls;
        ck(got==1&&wide[0]==f->wide[0],"decode_first");
        p->decoded+=(int)got;
        check_cursor(p,in==f->bytes+f->first);
        check_state(p,&dec);
        check_guard(p,wide[1]==0x55&&wide[4]==0x55);
        got=wcsrtombs(out,&win,f->first-1,&enc);++p->encode_calls;
        ck(got==0,"short_capacity");++p->short_checks;
        check_cursor(p,win==f->wide);
        check_state(p,&enc);
        check_guard(p,out[0]=='Z'&&out[BUF-1]=='Z');
        got=wcsrtombs(out,&win,f->first,&enc);++p->encode_calls;
        ck(got==f->first&&memcmp(out,f->bytes,got)==0,"encode_first");
        p->encoded+=(int)got;p->first_rows[g]=(int)got;
        check_cursor(p,win==f->wide+1);
        check_state(p,&enc);
        check_guard(p,out[f->first]=='Z'&&out[BUF-1]=='Z');
        rendezvous(p);
        check_cursor(p,in==f->bytes+f->first&&win==f->wide+1);
        ck(wide[0]==f->wide[0]&&memcmp(out,f->bytes,f->first)==0,"partial_output_preserved");
        got=mbsrtowcs(wide+1,&in,3,&dec);++p->decode_calls;
        ck(got==2,"decode_remaining");p->decoded+=(int)got;
        check_cursor(p,in==NULL);
        check_state(p,&dec);
        check_guard(p,wide[3]==0&&wide[4]==0x55);
        for(int j=0;j<CHARS;++j){ck(wide[j]==f->wide[j],"wide_value");++p->wide_matches;}
        got=wcsrtombs(out+f->first,&win,sizeof out-f->first,&enc);++p->encode_calls;
        ck(got==f->length-f->first,"encode_remaining");
        p->encoded+=(int)got;p->byte_rows[g]=(int)(got+f->first);
        check_cursor(p,win==NULL);
        check_state(p,&enc);
        check_guard(p,out[f->length]=='\0'&&out[f->length+1]=='Z'&&out[BUF-1]=='Z');
        for(size_t j=0;j<f->length;++j){ck(out[j]==f->bytes[j],"utf8_byte");++p->byte_matches;}
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
    }
    ck(uselocale(old)==p->locale,"locale_restore");++p->locale_restores;
    ck(uselocale((locale_t)0)==old,"locale_restored");++p->locale_queries;
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(fixtures[0].first==1&&fixtures[0].length==6);
    REF(fixtures[1].first==2&&fixtures[1].length==6);
    REF(fixtures[2].first==4&&fixtures[2].length==7);
    REF(fixtures[0].wide[1]==0x20ac&&fixtures[0].wide[2]==0xe9);
    REF(fixtures[1].wide[0]==0xa2&&fixtures[1].wide[2]==0x4e2d);
    REF(fixtures[2].wide[0]==0x1f600&&fixtures[2].wide[2]==0x3a9);
    REF(select_fixture(0,0)==0&&select_fixture(1,0)==1&&select_fixture(2,0)==2);
    REF(ROLES*PHASES*2==18);
    REF(ROLES*PHASES*3==27);
    REF((6+6+7)*ROLES==57);
    REF(ROLES*PHASES*6==54);
    REF(ROLES*PHASES*5==45);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostThreadMultibyteExecuted\":false,\"expectedFixtureRows\":[[0,1,2],[1,2,0],[2,0,1]],\"expectedFirstByteRows\":[[1,2,4],[2,4,1],[4,1,2]],\"expectedByteRows\":[[6,6,7],[6,7,6],[7,6,6]],\"expectedCreates\":2,\"expectedJoins\":2,\"expectedLocaleCreates\":3,\"expectedLocaleFrees\":3,\"expectedLocaleSets\":3,\"expectedLocaleQueries\":6,\"expectedLocaleRestores\":3,\"expectedDecodeCalls\":18,\"expectedEncodeCalls\":27,\"expectedDecoded\":27,\"expectedEncoded\":57,\"expectedCursorChecks\":54,\"expectedStateChecks\":45,\"expectedGuardChecks\":45,\"expectedWideMatches\":27,\"expectedByteMatches\":57,\"expectedShortChecks\":9,\"expectedWaits\":18,\"expectedSerialReturns\":6,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}\n",n);
    return 0;
}
static void print_rows(const char *name,int which){
    printf("\"%s\":[",name);
    for(int i=0;i<ROLES;++i){
        int *row=which==0?roles[i].fixture_rows:which==1?roles[i].first_rows:roles[i].byte_rows;
        printf("%s[%d,%d,%d]",i?",":"",row[0],row[1],row[2]);
    }
    puts("],");
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&sizeof(wchar_t)>=4,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,destroys=0,locale_creates=0,locale_frees=0;
    pthread_t ids[ROLES-1];
    for(int i=0;i<ROLES;++i){
        roles[i].index=i;
        roles[i].locale=newlocale(LC_CTYPE_MASK,"C.UTF-8",(locale_t)0);
        ck(roles[i].locale!=(locale_t)0,"owned_locale");++locale_creates;
    }
    for(int i=0;i<ROLES-1;++i){ck(pthread_create(&ids[i],NULL,worker,&roles[i+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int i=0;i<ROLES-1;++i){void *ret=NULL;ck(pthread_join(ids[i],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    int sets=0,queries=0,restores=0,dec=0,enc=0,decoded=0,encoded=0,cursors=0,states=0,guards=0,wide=0,bytes=0,shorts=0,waits=0,serial=0,identities=0;
    for(int i=0;i<ROLES;++i){
        struct role *p=&roles[i];
        freelocale(p->locale);++locale_frees;
        sets+=p->locale_sets;queries+=p->locale_queries;restores+=p->locale_restores;
        dec+=p->decode_calls;enc+=p->encode_calls;decoded+=p->decoded;encoded+=p->encoded;
        cursors+=p->cursors;states+=p->states;guards+=p->guards;wide+=p->wide_matches;bytes+=p->byte_matches;shorts+=p->short_checks;
        waits+=p->waits;serial+=p->serial;identities+=p->identities;
    }
    ck(creates==2&&joins==2&&identities==2&&destroys==1&&locale_creates==3&&locale_frees==3&&sets==3&&queries==6&&restores==3,"lifecycle_counts");
    ck(dec==18&&enc==27&&decoded==27&&encoded==57&&cursors==54&&states==45&&guards==45&&wide==27&&bytes==57&&shorts==9&&waits==18&&serial==6,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_thread_multibyte\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_rows("observedFixtureRows",0);print_rows("observedFirstByteRows",1);print_rows("observedByteRows",2);
    printf("\"creates\":%d,\"joins\":%d,\"localeCreates\":%d,\"localeFrees\":%d,\"localeSets\":%d,\"localeQueries\":%d,\"localeRestores\":%d,\n",creates,joins,locale_creates,locale_frees,sets,queries,restores);
    printf("\"decodeCalls\":%d,\"encodeCalls\":%d,\"decoded\":%d,\"encoded\":%d,\"cursorChecks\":%d,\"stateChecks\":%d,\"guardChecks\":%d,\"wideMatches\":%d,\"byteMatches\":%d,\"shortChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",dec,enc,decoded,encoded,cursors,states,guards,wide,bytes,shorts,waits,serial,identities,destroys);
    puts("\"hostThreadMultibyteVerified\":true,\"restartableConversionsVerified\":true,\"noPartialCharacterWriteVerified\":true,\"sourceCursorVerified\":true,\"ownedStateIsolationVerified\":true,\"localeRestorationVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidThreadMultibyteExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"invalidUtf8Tested\":false,\"incompleteInputTested\":false,\"statefulEncodingTested\":false,\"globalLocaleMutationUsed\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_thread_multibyte_oracle_pass\"\n}");
    return 0;
}
