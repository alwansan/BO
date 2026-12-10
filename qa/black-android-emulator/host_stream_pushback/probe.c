#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, STREAMS=2, OPS=14 };
static const unsigned char fixture[2][3]={{65,0,66},{113,0,114}};
enum action { READ, PUSH, SEEK };
static const enum action plan[OPS]={READ,PUSH,READ,READ,PUSH,READ,READ,READ,PUSH,READ,READ,PUSH,SEEK,READ};
static const int push_value[OPS]={0,165,0,0,0,0,0,0,255,0,0,126,0,0};
static const long pos_expected[OPS]={1,0,1,2,1,2,3,3,2,3,3,2,0,1};
static const int eof_expected[OPS]={0,0,0,0,0,0,0,1,0,0,1,0,0,0};
struct role { int index; pthread_t self; int value[PHASES][STREAMS][OPS],pos[PHASES][STREAMS][OPS],eof[PHASES][STREAMS][OPS];
 int reads,pushes,seeks,eofs,checks,opens,closes,waits,serial,identities; };
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_stream_pushback_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static int choose(int r,int g,int b){return (r+g+b)%2;}
static int expected(int f,int op){
 const int values[OPS]={fixture[f][0],165,165,0,0,0,fixture[f][2],EOF,255,255,EOF,126,0,fixture[f][0]};
 return values[op];
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void run_role(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  unsigned char input[STREAMS][5],saved[STREAMS][5];FILE *streams[STREAMS];
  memset(input,0x5a,sizeof input);
  for(int b=0;b<STREAMS;++b){memcpy(input[b]+1,fixture[choose(p->index,g,b)],3);streams[b]=fmemopen(input[b]+1,3,"r");ck(streams[b]!=NULL,"open");++p->opens;}
  memcpy(saved,input,sizeof input);rendezvous(p);
  for(int op=0;op<OPS;++op)for(int k=0;k<STREAMS;++k){
   int b=(k+g)%STREAMS,f=choose(p->index,g,b),other=1-b;
   long peer=ftell(streams[other]);int peer_eof=!!feof(streams[other]);
   ck(peer>=0&&!ferror(streams[other]),"peer_before");
   int v;
   if(plan[op]==READ){v=fgetc(streams[b]);++p->reads;if(v==EOF)++p->eofs;}
   else if(plan[op]==PUSH){v=ungetc(push_value[op],streams[b]);++p->pushes;}
   else{v=fseek(streams[b],0,SEEK_SET);++p->seeks;}
   long pos=ftell(streams[b]);int at_eof=!!feof(streams[b]);
   ck(v==expected(f,op),"return");ck(pos==pos_expected[op],"position");ck(at_eof==eof_expected[op]&&!ferror(streams[b]),"eof_and_error");
   ck(ftell(streams[other])==peer&&!!feof(streams[other])==peer_eof&&!ferror(streams[other]),"peer_preserved");
   ck(memcmp(input,saved,sizeof input)==0,"guarded_inputs_preserved");++p->checks;
   p->value[g][b][op]=v;p->pos[g][b][op]=(int)pos;p->eof[g][b][op]=at_eof;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"identity");++p->identities;}
  for(int b=0;b<STREAMS;++b){ck(fclose(streams[b])==0,"close");++p->closes;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 const char *names[]={"Value","Position","Eof"};
 printf("\"%s%sRows\":[",observed?"observed":"expected",names[kind]);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");
   for(int b=0;b<STREAMS;++b){printf("%s[",b?",":"");
    for(int o=0;o<OPS;++o){
     int v=kind==0?(observed?roles[r].value[g][b][o]:expected(choose(r,g,b),o)):kind==1?(observed?roles[r].pos[g][b][o]:(int)pos_expected[o]):(observed?roles[r].eof[g][b][o]:eof_expected[o]);
     printf("%s%d",o?",":"",v);
    }putchar(']');
   }putchar(']');
  }putchar(']');
 }printf("],");
}
static int selftest(void){
 int n=0;
 #define REF(x) do{ck((x),"reference");++n;}while(0)
 for(int f=0;f<2;++f){
  int cursor=0,pending=-1,eof=0,values[OPS],positions[OPS],flags[OPS],reads=0,pushes=0,seeks=0;
  for(int o=0;o<OPS;++o){
   if(plan[o]==PUSH){pending=push_value[o];--cursor;eof=0;values[o]=pending;++pushes;}
   else if(plan[o]==SEEK){cursor=0;pending=-1;eof=0;values[o]=0;++seeks;}
   else{++reads;if(pending>=0){values[o]=pending;pending=-1;++cursor;}else if(cursor==3){values[o]=EOF;eof=1;}else{values[o]=fixture[f][cursor++];}}
   positions[o]=cursor;flags[o]=eof;
  }
  int same=1;for(int o=0;o<OPS;++o)if(values[o]!=expected(f,o)||positions[o]!=pos_expected[o]||flags[o]!=eof_expected[o])same=0;
  REF(same);REF(reads==9&&pushes==4&&seeks==1);REF(values[3]==0&&values[5]==0);
  REF(flags[7]&&!flags[8]&&values[9]==255);REF(flags[10]&&!flags[11]&&positions[12]==0);REF(values[13]==fixture[f][0]&&pending==-1&&cursor==1);
 }
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostStreamPushbackExecuted\":false,",n);
 for(int k=0;k<3;++k)rows(0,k);
 puts("\"expectedReads\":108,\"expectedPushes\":48,\"expectedSeeks\":12,\"expectedEofs\":24,\"expectedChecks\":168,\"expectedOpens\":12,\"expectedCloses\":12,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0,"host_scope");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"ci_provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");pthread_t ids[ROLES-1];
 for(int r=0;r<ROLES;++r)roles[r].index=r;
 for(int r=1;r<ROLES;++r)ck(pthread_create(&ids[r-1],NULL,worker,&roles[r])==0,"create");
 run_role(&roles[0],ids);
 for(int r=1;r<ROLES;++r)ck(pthread_join(ids[r-1],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int reads=0,pushes=0,seeks=0,eofs=0,checks=0,opens=0,closes=0,waits=0,serial=0,identities=0;
 for(int r=0;r<ROLES;++r){struct role *p=&roles[r];reads+=p->reads;pushes+=p->pushes;seeks+=p->seeks;eofs+=p->eofs;checks+=p->checks;opens+=p->opens;closes+=p->closes;waits+=p->waits;serial+=p->serial;identities+=p->identities;}
 ck(reads==108&&pushes==48&&seeks==12&&eofs==24&&checks==168&&opens==12&&closes==12&&waits==12&&serial==4&&identities==2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_stream_pushback\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run,sha);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"reads\":%d,\"pushes\":%d,\"seeks\":%d,\"eofs\":%d,\"checks\":%d,\"opens\":%d,\"closes\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",reads,pushes,seeks,eofs,checks,opens,closes,waits,serial,identities);
 puts("\"hostStreamPushbackVerified\":true,\"binaryZeroVerified\":true,\"eofClearedByPushbackVerified\":true,\"seekDiscardsPushbackVerified\":true,\"exactPositionVerified\":true,\"ownedPeerPreserved\":true,\"guardedInputsPreserved\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
 puts("\"androidStreamPushbackExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"multiplePendingPushbacksTested\":false,\"invalidInputsTested\":false,\"fileBackedStreamTested\":false,\"sharedStreamMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_stream_pushback_oracle_pass\"}\n");
 return 0;
}
