#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <math.h>
#include <float.h>
#include <limits.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6 };
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128,"binary32/64 required");
struct fixture { double x,root;float xf,rootf;int integer_root,exponent64,exponent32; };
static const struct fixture fixtures[CASES]={
 {8,2,8,2,2,0,0},
 {-27,-3,-27,-3,-3,0,0},
 {0.0,0.0,0.0f,0.0f,0,0,0},
 {-0.0,-0.0,-0.0f,-0.0f,0,0,0},
 {27*0x1p600,3*0x1p200,27*0x1p90f,3*0x1p30f,3,200,30},
 {-125*0x1p-600,-5*0x1p-200,-125*0x1p-90f,-5*0x1p-30f,-5,-200,-30}
};
static double (*volatile lab_cbrt64)(double)=cbrt;
static float (*volatile lab_cbrt32)(float)=cbrtf;
struct input {double d;float f;};
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t result[PHASES][CASES][2],distance[PHASES][CASES][2];int doubles,floats,bounded,signs,zero,scaled,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_cube_root_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static uint64_t distance(uint64_t a,uint64_t b){return a>=b?a-b:b-a;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct input cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);const struct fixture *v=&fixtures[f];p->f[g][i]=f;cs[i].d=v->x;cs[i].f=v->xf;}
  rendezvous(p);
  for(int k=0;k<CASES;++k){int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *v=&fixtures[f];
   for(int m=0;m<2;++m){
    struct input saved[CASES];memcpy(saved,cs,sizeof saved);
    uint64_t got,expected;int valid;
    if(m==0){double z=lab_cbrt64(cs[i].d);++p->doubles;got=db(z);expected=db(v->root);valid=isfinite(z)&&(signbit(z)!=0)==(signbit(cs[i].d)!=0);}
    else{float z=lab_cbrt32(cs[i].f);++p->floats;got=fb(z);expected=fb(v->rootf);valid=isfinite(z)&&(signbit(z)!=0)==(signbit(cs[i].f)!=0);}
    ck(valid,"finite sign");++p->signs;
    uint64_t delta=distance(got,expected);
    ck(delta<=2,"two-ULP bound");++p->bounded;
    if(f==2||f==3){ck(got==expected,"exact signed zero");++p->zero;}
    if(f>=4)++p->scaled;
    p->result[g][i][m]=got;p->distance[g][i][m]=delta;
    ck(memcmp(&cs[i],&saved[i],sizeof cs[i])==0,"input");++p->inputs;
    for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&cs[j],&saved[j],sizeof cs[j])==0,"peer");
    ++p->peers;
   }
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"identity");++p->identities;}
 }
}
static void *worker(void *arg){role_run(arg,NULL);return NULL;}
static void rows(int observed,int kind){
 const char *name=kind==0?"Fixture":kind==1?"Bit":"Ulp";
 printf("\"%s%sRows\":[",observed?"observed":"expected",name);
 for(int r=0;r<ROLES;++r){printf("%s[",r?",":"");for(int g=0;g<PHASES;++g){printf("%s[",g?",":"");for(int i=0;i<CASES;++i){
  if(i)putchar(',');
  int f=choose(r,g,i);
  if(kind==0){printf("%d",observed?roles[r].f[g][i]:f);continue;}
  putchar('[');
  for(int m=0;m<2;++m){
   if(m)putchar(',');
   if(kind==1){uint64_t v=observed?roles[r].result[g][i][m]:m==0?db(fixtures[f].root):fb(fixtures[f].rootf);printf("\"%0*" PRIx64 "\"",m==0?16:8,v);}
   else printf("%" PRIu64,roles[r].distance[g][i][m]);
  }putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){const struct fixture *v=&fixtures[f];
  double s64=f==4?0x1p200:f==5?0x1p-200:1.0, i64=f==4?0x1p600:f==5?0x1p-600:1.0;
  float s32=f==4?0x1p30f:f==5?0x1p-30f:1.0f, i32=f==4?0x1p90f:f==5?0x1p-90f:1.0f;
  int r=v->integer_root,cube=r*r*r;
  ck(v->x/i64==cube&&v->root/s64==r&&(signbit(v->root)!=0)==(signbit(v->x)!=0),"integer root64");++n;
  ck(v->xf/i32==cube&&v->rootf/s32==r&&(signbit(v->rootf)!=0)==(signbit(v->xf)!=0),"integer root32");++n;
 }
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostCubeRootExecuted\":false,",n);rows(0,0);rows(0,1);
 puts("\"ulpLimit\":2,\"expectedDoubles\":36,\"expectedFloats\":36,\"expectedBounded\":72,\"expectedSigns\":72,\"expectedZero\":24,\"expectedScaled\":24,\"expectedInputs\":72,\"expectedPeers\":72,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
 return 0;
}
int main(int argc,char **argv){
 if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
 ck(argc==1,"arguments");struct utsname u;ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0&&geteuid()!=0,"host scope");representation();
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");ck(run!=NULL&&sha!=NULL,"CI provenance");
 ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier init");pthread_t ids[ROLES-1];
 for(int i=0;i<ROLES;++i)roles[i].index=i;
 for(int i=1;i<ROLES;++i)ck(pthread_create(&ids[i-1],NULL,worker,&roles[i])==0,"create");
 role_run(&roles[0],ids);
 for(int i=0;i<ROLES-1;++i)ck(pthread_join(ids[i],NULL)==0,"join");
 ck(pthread_barrier_destroy(&gate)==0,"destroy");
 int d=0,f=0,b=0,si=0,ze=0,sc=0,in=0,pe=0,wa=0,se=0,id=0;uint64_t maxulp=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];d+=p->doubles;f+=p->floats;b+=p->bounded;si+=p->signs;ze+=p->zero;sc+=p->scaled;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;
  for(int g=0;g<PHASES;++g)for(int k=0;k<CASES;++k)for(int m=0;m<2;++m)if(p->distance[g][k][m]>maxulp)maxulp=p->distance[g][k][m];}
 ck(d==36&&f==36&&b==72&&si==72&&ze==24&&sc==24&&in==72&&pe==72&&wa==12&&se==4&&id==2&&maxulp<=2,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_cube_root\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"ulpLimit\":2,\"maxUlp\":%" PRIu64 ",\"doubles\":%d,\"floats\":%d,\"bounded\":%d,\"signs\":%d,\"zero\":%d,\"scaled\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",maxulp,d,f,b,si,ze,sc,in,pe,wa,se,id);
 puts("\"hostCubeRootVerified\":true,\"binaryRepresentationVerified\":true,\"boundedFiniteRootsVerified\":true,\"signedZeroVerified\":true,\"scaledNormalInputsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidCubeRootExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"overflowTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_cube_root_oracle_pass\"}");
 return 0;
}
