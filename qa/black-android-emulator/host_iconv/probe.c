#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <iconv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, DIRS=2, FIXTURES=3, BYTES=10, CHUNKS=2, BUF=12 };
/* Four complete Unicode scalar values in each fixture; explicit LE, no BOM. */
static const unsigned char utf8[FIXTURES][BYTES]={
 {0x41,0xc2,0xa2,0xe2,0x82,0xac,0xf0,0x9f,0x99,0x82},
 {0x7a,0xc3,0xa9,0xe4,0xb8,0xad,0xf0,0x9f,0x9a,0x80},
 {0x51,0xce,0xa9,0xe0,0xa4,0x95,0xf0,0x9d,0x84,0x9e}
};
static const unsigned char utf16[FIXTURES][BYTES]={
 {0x41,0x00,0xa2,0x00,0xac,0x20,0x3d,0xd8,0x42,0xde},
 {0x7a,0x00,0xe9,0x00,0x2d,0x4e,0x3d,0xd8,0x80,0xde},
 {0x51,0x00,0xa9,0x03,0x15,0x09,0x34,0xd8,0x1e,0xdd}
};
struct lab_iconv_role {
 int index; pthread_t self;
 int fixture[PHASES]; unsigned char output[PHASES][DIRS][BYTES];
 int opens,conversions,bytes_in,bytes_out,byte_checks,cursor_checks,input_checks,guard_checks,suffix_checks,prefix_checks,resets,reset_checks,closes,waits,serial,identities;
};
static struct lab_iconv_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_iconv_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g){return (r+g)%FIXTURES;}
static void rendezvous(struct lab_iconv_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void convert(struct lab_iconv_role *p,int g,int d,iconv_t cd,int f){
 const unsigned char *source=d==0?utf8[f]:utf16[f],*want=d==0?utf16[f]:utf8[f];
 const size_t in_first=d==0?3:4,out_first=d==0?4:3;
 unsigned char in[BUF],saved[BUF],out[BUF],prefix[BYTES];
 memset(in,0x5a,sizeof in);memcpy(in+1,source,BYTES);memcpy(saved,in,sizeof in);
 memset(out,0xa5,sizeof out);
 size_t consumed=0,produced=0;
 for(int k=0;k<CHUNKS;++k){
  size_t ni=k==0?in_first:BYTES-in_first,no=k==0?out_first:BYTES-out_first;
  size_t il=ni,ol=no;char *ip=(char *)in+1+consumed,*op=(char *)out+1+produced;
  ck(iconv(cd,&ip,&il,&op,&ol)==0,"valid_conversion");++p->conversions;
  ck(il==0&&ol==0&&ip==(char *)in+1+consumed+ni&&op==(char *)out+1+produced+no,"exact_cursor_and_capacity");
  ++p->cursor_checks;p->bytes_in+=(int)(ni-il);p->bytes_out+=(int)(no-ol);
  for(size_t j=0;j<no;++j){ck(out[1+produced+j]==want[produced+j],"output_byte");++p->byte_checks;}
  ck(memcmp(in,saved,sizeof in)==0,"input_preservation");++p->input_checks;
  ck(out[0]==0xa5&&out[BUF-1]==0xa5,"output_guards");++p->guard_checks;
  consumed+=ni;produced+=no;
  if(k==0){
   for(size_t j=produced;j<BYTES;++j)ck(out[1+j]==0xa5,"unused_output_suffix");
   ++p->suffix_checks;memcpy(prefix,out+1,produced);
  }else{ck(memcmp(prefix,out+1,out_first)==0,"prior_chunk_preserved");++p->prefix_checks;}
 }
 ck(consumed==BYTES&&produced==BYTES,"total_bytes");
 unsigned char before_reset[BUF];memcpy(before_reset,out,sizeof out);
 ck(iconv(cd,NULL,NULL,NULL,NULL)==0,"stateless_reset");++p->resets;
 ck(memcmp(out,before_reset,sizeof out)==0&&memcmp(in,saved,sizeof in)==0,"reset_storage_preservation");++p->reset_checks;
 memcpy(p->output[g][d],out+1,BYTES);
}
static void run_role(struct lab_iconv_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  int f=choose(p->index,g);p->fixture[g]=f;
  iconv_t cd[DIRS]={iconv_open("UTF-16LE","UTF-8"),iconv_open("UTF-8","UTF-16LE")};
  for(int d=0;d<DIRS;++d){ck(cd[d]!=(iconv_t)-1,"open");++p->opens;}
  for(int d=0;d<DIRS;++d){
   rendezvous(p);convert(p,g,d,cd[d],f);
   ck(iconv_close(cd[d])==0,"close");++p->closes;
   rendezvous(p);
   if(ids!=NULL&&g==0&&d==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
  }
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed){
 printf("\"%sFixtureRows\":[",observed?"observed":"expected");
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");for(int g=0;g<PHASES;++g)printf("%s%d",g?",":"",observed?roles[r].fixture[g]:choose(r,g));putchar(']');}
 printf("],\"%sOutputRows\":[",observed?"observed":"expected");
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int d=0;d<DIRS;++d){
    const unsigned char *row=observed?roles[r].output[g][d]:(d==0?utf16[choose(r,g)]:utf8[choose(r,g)]);
    printf("%s[",d?",":"");for(int j=0;j<BYTES;++j)printf("%s%u",j?",":"",(unsigned)row[j]);putchar(']');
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
 REF(utf8[0][0]==0x41&&utf16[0][0]==0x41&&utf16[0][1]==0);
 REF(utf8[0][1]==0xc2&&utf8[0][2]==0xa2&&utf16[0][2]==0xa2);
 REF(utf16[0][4]==0xac&&utf16[0][5]==0x20);
 REF(utf16[0][6]==0x3d&&utf16[0][7]==0xd8&&utf16[0][8]==0x42&&utf16[0][9]==0xde);
 REF(utf16[1][4]==0x2d&&utf16[1][5]==0x4e);
 REF(utf16[1][8]==0x80&&utf16[1][9]==0xde);
 REF(utf16[2][2]==0xa9&&utf16[2][3]==0x03);
 REF(utf16[2][6]==0x34&&utf16[2][7]==0xd8&&utf16[2][8]==0x1e&&utf16[2][9]==0xdd);
 REF(choose(0,0)==0&&choose(2,1)==0);
 REF(ROLES*PHASES*DIRS*CHUNKS==24);
 REF(ROLES*PHASES*DIRS*BYTES==120);
 REF(ROLES*PHASES*DIRS*2==24);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostIconvExecuted\":false,",n);
 print_rows(0);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedOpens\":12,\"expectedConversions\":24,\"expectedBytesIn\":120,\"expectedBytesOut\":120,\"expectedByteChecks\":120,\"expectedCursorChecks\":24,\"expectedInputChecks\":24,\"expectedGuardChecks\":24,\"expectedSuffixChecks\":12,\"expectedPrefixChecks\":12,\"expectedResets\":12,\"expectedResetChecks\":12,\"expectedCloses\":12,\"expectedWaits\":24,\"expectedSerialReturns\":8,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;
 ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
 pthread_t ids[ROLES-1];int creates=0,joins=0,destroys=0;
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
 ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
 struct lab_iconv_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_iconv_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(opens);ADD(conversions);ADD(bytes_in);ADD(bytes_out);ADD(byte_checks);ADD(cursor_checks);ADD(input_checks);ADD(guard_checks);ADD(suffix_checks);ADD(prefix_checks);ADD(resets);ADD(reset_checks);ADD(closes);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==24&&t.serial==8,"lifecycle");
 ck(t.opens==12&&t.closes==12&&t.resets==12&&t.reset_checks==12&&t.conversions==24&&t.bytes_in==120&&t.bytes_out==120&&t.byte_checks==120&&t.cursor_checks==24&&t.input_checks==24&&t.guard_checks==24&&t.suffix_checks==12&&t.prefix_checks==12,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_iconv\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 print_rows(1);putchar('\n');
 printf("\"creates\":%d,\"joins\":%d,\"opens\":%d,\"conversions\":%d,\"bytesIn\":%d,\"bytesOut\":%d,\"byteChecks\":%d,\"cursorChecks\":%d,\"inputChecks\":%d,\"guardChecks\":%d,\"suffixChecks\":%d,\"prefixChecks\":%d,\"resets\":%d,\"resetChecks\":%d,\"closes\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.opens,t.conversions,t.bytes_in,t.bytes_out,t.byte_checks,t.cursor_checks,t.input_checks,t.guard_checks,t.suffix_checks,t.prefix_checks,t.resets,t.reset_checks,t.closes,t.waits,t.serial,t.identities,destroys);
 puts("\"hostIconvVerified\":true,\"ownedDescriptorsVerified\":true,\"bidirectionalEncodingVerified\":true,\"chunkBoundaryVerified\":true,\"exactCapacityAndCursorsVerified\":true,\"ownedInputsPreserved\":true,\"priorChunkPreserved\":true,\"statelessResetVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
 puts("\"androidIconvExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidEncodingTested\":false,\"incompleteSequenceTested\":false,\"insufficientCapacityTested\":false,\"statefulEncodingTested\":false,\"sharedDescriptorMutationTested\":false,\"globalLocaleMutationUsed\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_iconv_oracle_pass\"\n}");
 return 0;
}
