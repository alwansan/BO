#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <arpa/inet.h>
#include <endian.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=3, FAMILIES=4, MAX=8, BUF=10 };
static const int widths[FAMILIES]={2,4,8,8};
/* Network 16/32, explicit big/little 64. No socket or external data. */
static const uint64_t fixtures[CASES][FAMILIES]={
 {0x0123,0x89abcdef,UINT64_C(0x0123456789abcdef),UINT64_C(0x0123456789abcdef)},
 {0x80ff,0x80000001,UINT64_C(0x8000000000000001),UINT64_C(0x8000000000000001)},
 {0xffff,0,UINT64_C(0xff00aa5501020304),UINT64_C(0xff00aa5501020304)}
};
static const unsigned char literal[CASES][FAMILIES][MAX]={
 {{0x01,0x23},{0x89,0xab,0xcd,0xef},{0x01,0x23,0x45,0x67,0x89,0xab,0xcd,0xef},{0xef,0xcd,0xab,0x89,0x67,0x45,0x23,0x01}},
 {{0x80,0xff},{0x80,0x00,0x00,0x01},{0x80,0,0,0,0,0,0,1},{1,0,0,0,0,0,0,0x80}},
 {{0xff,0xff},{0,0,0,0},{0xff,0,0xaa,0x55,1,2,3,4},{4,3,2,1,0x55,0xaa,0,0xff}}
};
static uint16_t (*volatile encode16)(uint16_t)=htons;
static uint16_t (*volatile decode16)(uint16_t)=ntohs;
static uint32_t (*volatile encode32)(uint32_t)=htonl;
static uint32_t (*volatile decode32)(uint32_t)=ntohl;
struct lab_byte_order_role {
 int index; pthread_t self;
 int fixture[PHASES][CASES];
 unsigned char wire[PHASES][CASES][FAMILIES][MAX];
 uint64_t decoded[PHASES][CASES][FAMILIES];
 int encodes,decodes,byte_checks,roundtrip_checks,guard_checks,input_checks,peer_checks,waits,serial,identities;
};
static struct lab_byte_order_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_byte_order_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int j){return (r+g+j)%CASES;}
static void reference_bytes(uint64_t x,int f,unsigned char out[MAX]){
 for(int i=0;i<widths[f];++i){
  int shift=8*(f==3?i:widths[f]-1-i);
  out[i]=(unsigned char)(x>>shift);
 }
}
static void encode(uint64_t v,int f,unsigned char *dst){
 if(f==0){uint16_t x=encode16((uint16_t)v);memcpy(dst,&x,sizeof x);}
 else if(f==1){uint32_t x=encode32((uint32_t)v);memcpy(dst,&x,sizeof x);}
 else{uint64_t x=f==2?htobe64(v):htole64(v);memcpy(dst,&x,sizeof x);}
}
static uint64_t decode(const unsigned char *src,int f){
 if(f==0){uint16_t x;memcpy(&x,src,sizeof x);return decode16(x);}
 if(f==1){uint32_t x;memcpy(&x,src,sizeof x);return decode32(x);}
 uint64_t x;memcpy(&x,src,sizeof x);return f==2?be64toh(x):le64toh(x);
}
static void rendezvous(struct lab_byte_order_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_byte_order_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  uint64_t input[CASES][FAMILIES],saved[CASES][FAMILIES];
  for(int j=0;j<CASES;++j){
   int f=choose(p->index,g,j);p->fixture[g][j]=f;
   memcpy(input[j],fixtures[f],sizeof input[j]);
  }
  memcpy(saved,input,sizeof input);
  rendezvous(p);
  for(int j=0;j<CASES;++j){
   unsigned char wire[FAMILIES][BUF],expect[FAMILIES][BUF];
   memset(wire,0x5a,sizeof wire);memset(expect,0x5a,sizeof expect);
   for(int f=0;f<FAMILIES;++f)reference_bytes(input[j][f],f,expect[f]+1);
   for(int f=0;f<FAMILIES;++f){
    unsigned char before[FAMILIES][BUF],inbound[BUF],inbound_saved[BUF];
    memcpy(before,wire,sizeof wire);
    encode(input[j][f],f,wire[f]+1);++p->encodes;
    for(int i=0;i<widths[f];++i){
     ck(wire[f][i+1]==expect[f][i+1],"exact_wire_byte");++p->byte_checks;
     p->wire[g][j][f][i]=wire[f][i+1];
    }
    ck(wire[f][0]==0x5a,"left_guard");
    for(int i=widths[f]+1;i<BUF;++i)ck(wire[f][i]==0x5a,"right_guard");
    ++p->guard_checks;
    /* Independently populated incoming bytes, not only the encoder's output. */
    memcpy(inbound,expect[f],BUF);memcpy(inbound_saved,inbound,BUF);
    uint64_t v=decode(inbound+1,f);++p->decodes;
    ck(v==input[j][f],"decoded_value");++p->roundtrip_checks;
    p->decoded[g][j][f]=v;
    ck(memcmp(inbound,inbound_saved,BUF)==0&&memcmp(input,saved,sizeof input)==0,"inputs_preserved");++p->input_checks;
    for(int k=0;k<FAMILIES;++k)if(k!=f)ck(memcmp(wire[k],before[k],BUF)==0,"peer_buffer_preserved");
    ++p->peer_checks;
   }
   ck(memcmp(wire,expect,sizeof wire)==0,"all_encoded_buffers");
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int type){
 const char *names[]={"Fixture","Wire","Decoded"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[type]);
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int j=0;j<CASES;++j){
    int k=choose(r,g,j);if(j)putchar(',');
    if(type==0){printf("%d",observed?roles[r].fixture[g][j]:k);continue;}
    putchar('[');
    for(int f=0;f<FAMILIES;++f){
     if(f)putchar(',');
     if(type==1){
      putchar('[');
      for(int i=0;i<widths[f];++i)printf("%s%u",i?",":"",(unsigned)(observed?roles[r].wire[g][j][f][i]:literal[k][f][i]));
      putchar(']');
     }else printf("\"%016" PRIx64 "\"",observed?roles[r].decoded[g][j][f]:fixtures[k][f]);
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
 for(int k=0;k<CASES;++k)for(int f=0;f<FAMILIES;++f){
  unsigned char bytes[MAX]={0};reference_bytes(fixtures[k][f],f,bytes);
  ck(memcmp(bytes,literal[k][f],MAX)==0,"reference_literal");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostByteOrderExecuted\":false,",n);
 for(int t=0;t<3;++t)print_rows(0,t);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedEncodes\":72,\"expectedDecodes\":72,\"expectedByteChecks\":396,\"expectedRoundtripChecks\":72,\"expectedGuardChecks\":72,\"expectedInputChecks\":72,\"expectedPeerChecks\":72,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;
 ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
 const uint16_t endian_check=1;unsigned char first=0;memcpy(&first,&endian_check,1);
 ck(first==1,"little_endian_host");
 pthread_t ids[ROLES-1];int creates=0,joins=0,destroys=0;
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
 run_role(&roles[0],ids);
 for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
 ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
 struct lab_byte_order_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_byte_order_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(encodes);ADD(decodes);ADD(byte_checks);ADD(roundtrip_checks);ADD(guard_checks);ADD(input_checks);ADD(peer_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.encodes==72&&t.decodes==72&&t.byte_checks==396&&t.roundtrip_checks==72&&t.guard_checks==72&&t.input_checks==72&&t.peer_checks==72,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_byte_order\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\"littleEndianHost\":true,\n",run?run:"local",sha?sha:"local");
 for(int f=0;f<3;++f){print_rows(1,f);putchar('\n');}
 printf("\"creates\":%d,\"joins\":%d,\"encodes\":%d,\"decodes\":%d,\"byteChecks\":%d,\"roundtripChecks\":%d,\"guardChecks\":%d,\"inputChecks\":%d,\"peerChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.encodes,t.decodes,t.byte_checks,t.roundtrip_checks,t.guard_checks,t.input_checks,t.peer_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostByteOrderVerified\":true,\"network16And32Verified\":true,\"bigLittle64Verified\":true,\"exactWireBytesVerified\":true,\"independentInboundVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeerPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidByteOrderExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"bigEndianHostTested\":false,\"invalidPointerTested\":false,\"outOfBoundsTested\":false,\"sharedBufferMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_byte_order_oracle_pass\"\n}");
 return 0;
}
