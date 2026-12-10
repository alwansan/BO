#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, STREAMS=2, N=14, RECORDS=3, OPS=4, MAX=9, GUARDED=16 };
static const unsigned char fixture[STREAMS][N]={
 {'A',0,'B','C','D','E','F','G','\n','\n','T',0,'X','Y'},
 {'q','r',0,'s','t','u','v','w','|','|',0,'z','1','2'}
};
static const int delimiters[STREAMS]={'\n','|'};
static const int lengths[OPS]={9,1,4,-1};
static const int starts[RECORDS]={0,9,10};
static const int positions[OPS]={9,10,14,14};
struct lab_delimited_role {
 int index; pthread_t self;
 int fixtures[PHASES][STREAMS],lengths[PHASES][STREAMS][OPS],positions[PHASES][STREAMS][OPS];
 unsigned char observed[PHASES][STREAMS][RECORDS][MAX];
 int opens,closes,allocates,frees,calls,records,eofs,byte_checks,length_checks,terminator_checks,capacity_checks,growth_checks,position_checks,input_checks,peer_checks,waits,serial,identities;
};
static struct lab_delimited_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_delimited_read_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int b){return (r+g+b)%STREAMS;}
static void rendezvous(struct lab_delimited_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_delimited_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  unsigned char input[STREAMS][GUARDED],saved[STREAMS][GUARDED];
  FILE *stream[STREAMS];char *line[STREAMS];size_t cap[STREAMS];
  memset(input,0x5a,sizeof input);
  for(int b=0;b<STREAMS;++b){
   int f=choose(p->index,g,b);p->fixtures[g][b]=f;
   memcpy(input[b]+1,fixture[f],N);
   stream[b]=fmemopen(input[b]+1,N,"r");ck(stream[b]!=NULL,"owned_input_stream");++p->opens;
   line[b]=malloc(4);ck(line[b]!=NULL,"owned_initial_buffer");++p->allocates;
   memset(line[b],0x5a,4);cap[b]=4;
  }
  memcpy(saved,input,sizeof input);
  ck(line[0]!=line[1],"distinct_allocations");
  rendezvous(p);
  for(int op=0;op<OPS;++op)for(int b=0;b<STREAMS;++b){
   int f=p->fixtures[g][b];
   long peer=ftell(stream[1-b]);ck(peer>=0,"peer_position_before");
   ssize_t got=getdelim(&line[b],&cap[b],delimiters[f],stream[b]);++p->calls;
   ck(got==(ssize_t)lengths[op],"exact_record_length");++p->length_checks;
   p->lengths[g][b][op]=(int)got;
   if(op<RECORDS){
    ++p->records;
    ck(line[b]!=NULL&&cap[b]>=(size_t)got+1,"sufficient_capacity");++p->capacity_checks;
    if(op==0){ck(cap[b]>4,"first_record_growth");++p->growth_checks;}
    for(int i=0;i<lengths[op];++i){
     unsigned char v=(unsigned char)line[b][i];
     ck(v==fixture[f][starts[op]+i],"exact_record_byte");++p->byte_checks;
     p->observed[g][b][op][i]=v;
    }
    ck(line[b][got]=='\0',"appended_terminator");++p->terminator_checks;
    ck(!ferror(stream[b]),"no_read_error");
   }else{
    ck(feof(stream[b])&&!ferror(stream[b]),"ordinary_eof");++p->eofs;
   }
   long pos=ftell(stream[b]);ck(pos==positions[op],"exact_stream_position");++p->position_checks;
   p->positions[g][b][op]=(int)pos;
   ck(memcmp(input,saved,sizeof input)==0,"guarded_inputs_preserved");++p->input_checks;
   ck(ftell(stream[1-b])==peer&&line[b]!=NULL&&line[b]!=line[1-b],"owned_peer_preserved");++p->peer_checks;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
  for(int b=0;b<STREAMS;++b){
   ck(fclose(stream[b])==0,"stream_close");++p->closes;
   free(line[b]);++p->frees;
  }
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int type){
 const char *names[]={"Fixture","Length","Position","Byte"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[type]);
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int b=0;b<STREAMS;++b){
    int f=choose(r,g,b);if(b)putchar(',');
    if(type==0){printf("%d",observed?roles[r].fixtures[g][b]:f);continue;}
    putchar('[');
    int count=type==3?RECORDS:OPS;
    for(int op=0;op<count;++op){
     if(op)putchar(',');
     if(type==1)printf("%d",observed?roles[r].lengths[g][b][op]:lengths[op]);
     else if(type==2)printf("%d",observed?roles[r].positions[g][b][op]:positions[op]);
     else{
      putchar('[');
      for(int i=0;i<lengths[op];++i)printf("%s%u",i?",":"",(unsigned)(observed?roles[r].observed[g][b][op][i]:fixture[f][starts[op]+i]));
      putchar(']');
     }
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
 for(int f=0;f<STREAMS;++f){
  int pos=0;
  for(int op=0;op<RECORDS;++op){
   int start=pos;
   while(pos<N){unsigned char v=fixture[f][pos++];if(v==delimiters[f])break;}
   REF(start==starts[op]&&pos-start==lengths[op]&&pos==positions[op]);
  }
  REF(pos==N&&lengths[3]==-1&&positions[3]==N);
  REF(fixture[f][8]==delimiters[f]&&fixture[f][9]==delimiters[f]);
  REF(fixture[f][N-1]!=delimiters[f]&&lengths[0]+1>4);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostDelimitedReadExecuted\":false,",n);
 for(int t=0;t<4;++t)print_rows(0,t);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedOpens\":12,\"expectedCloses\":12,\"expectedAllocates\":12,\"expectedFrees\":12,\"expectedCalls\":48,\"expectedRecords\":36,\"expectedEofs\":12,\"expectedByteChecks\":168,\"expectedLengthChecks\":48,\"expectedTerminatorChecks\":36,\"expectedCapacityChecks\":36,\"expectedGrowthChecks\":12,\"expectedPositionChecks\":48,\"expectedInputChecks\":48,\"expectedPeerChecks\":48,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;
 ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
 pthread_t ids[ROLES-1];int creates=0,joins=0,destroys=0;
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
 ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
 struct lab_delimited_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_delimited_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(opens);ADD(closes);ADD(allocates);ADD(frees);ADD(calls);ADD(records);ADD(eofs);ADD(byte_checks);ADD(length_checks);ADD(terminator_checks);ADD(capacity_checks);ADD(growth_checks);ADD(position_checks);ADD(input_checks);ADD(peer_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.opens==12&&t.closes==12&&t.allocates==12&&t.frees==12&&t.calls==48&&t.records==36&&t.eofs==12&&t.byte_checks==168&&t.length_checks==48&&t.terminator_checks==36&&t.capacity_checks==36&&t.growth_checks==12&&t.position_checks==48&&t.input_checks==48&&t.peer_checks==48,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_delimited_read\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 for(int f=0;f<4;++f){print_rows(1,f);putchar('\n');}
 printf("\"creates\":%d,\"joins\":%d,\"opens\":%d,\"closes\":%d,\"allocates\":%d,\"frees\":%d,\"calls\":%d,\"records\":%d,\"eofs\":%d,\"byteChecks\":%d,\"lengthChecks\":%d,\"terminatorChecks\":%d,\"capacityChecks\":%d,\"growthChecks\":%d,\"positionChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.opens,t.closes,t.allocates,t.frees,t.calls,t.records,t.eofs,t.byte_checks,t.length_checks,t.terminator_checks,t.capacity_checks,t.growth_checks,t.position_checks,t.input_checks,t.peer_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostDelimitedReadVerified\":true,\"delimiterIncludedVerified\":true,\"embeddedZeroVerified\":true,\"delimiterOnlyRecordVerified\":true,\"finalUnterminatedRecordVerified\":true,\"ordinaryEofVerified\":true,\"capacityGrowthVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeerPositionVerified\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
 puts("\"androidDelimitedReadExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"allocationFailureTested\":false,\"invalidPointerTested\":false,\"fileBackedStreamTested\":false,\"sharedStreamMutationTested\":false,\"postEofBufferContentsAsserted\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_delimited_read_oracle_pass\"\n}");
 return 0;
}
