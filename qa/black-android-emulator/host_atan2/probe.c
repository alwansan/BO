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
enum {ROLES=3,PHASES=2,CASES=16,ULP_LIMIT=2};
_Static_assert(CHAR_BIT==8&&sizeof(double)==8&&sizeof(float)==4&&FLT_RADIX==2&&DBL_MANT_DIG==53&&FLT_MANT_DIG==24&&DBL_MAX_EXP==1024&&FLT_MAX_EXP==128&&LDBL_MANT_DIG>=64,"binary32/64 and extended reference");
struct fixture {double y,x;};
static const struct fixture fixtures[CASES]={
 {1.0,2.0},
 {-1.0,2.0},
 {1.0,-2.0},
 {-1.0,-2.0},
 {1.0,1.0},
 {-1.0,1.0},
 {1.0,-1.0},
 {-1.0,-1.0},
 {0.0,1.0},
 {-0.0,1.0},
 {0.0,-1.0},
 {-0.0,-1.0},
 {1.0,0.0},
 {-1.0,0.0},
 {1.0,-0.0},
 {-1.0,-0.0}
};
static const uint64_t expected64[CASES]={UINT64_C(0x3fddac670561bb4f),UINT64_C(0xbfddac670561bb4f),UINT64_C(0x40056c6e7397f5ae),UINT64_C(0xc0056c6e7397f5ae),UINT64_C(0x3fe921fb54442d18),UINT64_C(0xbfe921fb54442d18),UINT64_C(0x4002d97c7f3321d2),UINT64_C(0xc002d97c7f3321d2),UINT64_C(0x0000000000000000),UINT64_C(0x8000000000000000),UINT64_C(0x400921fb54442d18),UINT64_C(0xc00921fb54442d18),UINT64_C(0x3ff921fb54442d18),UINT64_C(0xbff921fb54442d18),UINT64_C(0x3ff921fb54442d18),UINT64_C(0xbff921fb54442d18)};
static const uint32_t expected32[CASES]={UINT32_C(0x3eed6338),UINT32_C(0xbeed6338),UINT32_C(0x402b6374),UINT32_C(0xc02b6374),UINT32_C(0x3f490fdb),UINT32_C(0xbf490fdb),UINT32_C(0x4016cbe4),UINT32_C(0xc016cbe4),UINT32_C(0x00000000),UINT32_C(0x80000000),UINT32_C(0x40490fdb),UINT32_C(0xc0490fdb),UINT32_C(0x3fc90fdb),UINT32_C(0xbfc90fdb),UINT32_C(0x3fc90fdb),UINT32_C(0xbfc90fdb)};
static double (*volatile lab_angle64)(double,double)=atan2;
static float (*volatile lab_angle32)(float,float)=atan2f;
struct role {int index;pthread_t self;int f[PHASES][CASES];uint64_t bits[PHASES][CASES][2],ulp[PHASES][CASES][2];int calls[2],bounded,normal,zero,negzero,quadrant,axis,negative,repeat,symmetry,inputs,peers,waits,serial,identities;};
static struct role roles[ROLES];static pthread_barrier_t gate;
static void ck(int ok,const char *stage){if(!ok){fprintf(stderr,"host_atan2_failed:%s\n",stage);exit(EXIT_FAILURE);}}
static uint64_t db(double v){uint64_t u;memcpy(&u,&v,sizeof u);return u;}
static uint32_t fb(float v){uint32_t u;memcpy(&u,&v,sizeof u);return u;}
static uint64_t steps(uint64_t a,uint64_t b){return a>=b?a-b:b-a;}
static int choose(int r,int g,int i){return (r+g+i)%CASES;}
static void representation(void){ck(db(1.0)==UINT64_C(0x3ff0000000000000)&&fb(1.0f)==UINT32_C(0x3f800000)&&db(-0.0)==UINT64_C(0x8000000000000000)&&fb(-0.0f)==UINT32_C(0x80000000),"representation");}
static long double atan_series(long double x){long double t=x,s=x;for(int n=1;n<=200;++n){t=-t*x*x;s+=t/(2*n+1);}return s;}
static long double angle_reference(double y,double x){
 const long double pi=16*atan_series(1.0L/5)-4*atan_series(1.0L/239);
 long double z;
 if(y==0)z=x<0?pi:0.0L;
 else if(x==0)z=pi/2;
 else {z=(x==1||x==-1)?pi/4:atan_series(0.5L);if(x<0)z=pi-z;}
 return signbit(y)?-z:z;
}
static void rendezvous(struct role *p){int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier");++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;}
static void role_run(struct role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct fixture cs[CASES];memset(cs,0,sizeof cs);
  for(int i=0;i<CASES;++i){int f=choose(p->index,g,i);p->f[g][i]=f;cs[i]=fixtures[f];}
  rendezvous(p);
  for(int k=0;k<CASES;++k){
   int i=g?CASES-1-k:k,f=p->f[g][i];const struct fixture *q=&cs[i];
   for(int m=0;m<2;++m){
    struct fixture saved[CASES];memcpy(saved,cs,sizeof saved);
    double z;uint64_t got,want;
    if(m==0){z=lab_angle64(q->y,q->x);got=db(z);want=expected64[f];}
    else{float v=lab_angle32((float)q->y,(float)q->x);z=v;got=fb(v);want=expected32[f];}
    ++p->calls[m];ck(isfinite(z)&&(signbit(z)!=0)==(signbit(q->y)!=0),"finite signed result");
    uint64_t d=steps(got,want);
    if(f==8||f==9){ck(got==want,"signed zero");++p->zero;if(signbit(z))++p->negzero;}
    else{ck(isnormal(z)&&d<=ULP_LIMIT,"bounded normal");++p->normal;}
    if(f<8){double az=fabs(z);ck(q->x>0?(az>0&&az<1.5707963267948966):(az>1.5707963267948966&&az<3.141592653589793),"quadrant");++p->quadrant;}
    else ++p->axis;
    if(signbit(z))++p->negative;
    ++p->bounded;p->bits[g][i][m]=got;p->ulp[g][i][m]=d;
    if(g){int previous=(i+1)%CASES;ck(p->f[0][previous]==f&&p->bits[0][previous][m]==got&&p->ulp[0][previous][m]==d,"reordered context");++p->repeat;}
    ck(memcmp(&cs[i],&saved[i],sizeof cs[i])==0,"input");++p->inputs;
    for(int j=0;j<CASES;++j)if(j!=i)ck(memcmp(&cs[j],&saved[j],sizeof cs[j])==0,"peer");
    ++p->peers;
   }
  }
  for(int i=0;i<CASES;++i){
   int f=p->f[g][i],j=(i+(f%2?CASES-1:1))%CASES;
   ck(p->f[g][j]==(f^1),"paired y sign");
   for(int m=0;m<2;++m){uint64_t flip=m==0?UINT64_C(0x8000000000000000):UINT64_C(0x80000000);ck((p->bits[g][i][m]^flip)==p->bits[g][j][m],"odd y symmetry");++p->symmetry;}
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
  if(!kind){printf("%d",observed?roles[r].f[g][i]:f);continue;}
  putchar('[');for(int m=0;m<2;++m){if(m)putchar(',');if(kind==1){uint64_t v=observed?roles[r].bits[g][i][m]:m==0?expected64[f]:expected32[f];printf("\"%0*" PRIx64 "\"",m==0?16:8,v);}else printf("%" PRIu64,roles[r].ulp[g][i][m]);}putchar(']');
 }putchar(']');}putchar(']');}
 printf("],");
}
static int selftest(void){
 representation();int n=0;
 for(int f=0;f<CASES;++f){long double z=angle_reference(fixtures[f].y,fixtures[f].x);ck(db((double)z)==expected64[f],"extended double series");++n;ck(fb((float)z)==expected32[f],"extended float series");++n;}
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostAtan2Executed\":false,",n);rows(0,0);rows(0,1);
 puts("\"ulpLimit\":2,\"expectedAtan2\":96,\"expectedAtan2f\":96,\"expectedBounded\":192,\"expectedNormal\":168,\"expectedZero\":24,\"expectedNegativeZero\":12,\"expectedQuadrant\":96,\"expectedAxis\":96,\"expectedNegative\":96,\"expectedRepeat\":96,\"expectedSymmetry\":192,\"expectedInputs\":192,\"expectedPeers\":192,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedBarrierDestroys\":1}");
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
 int calls[2]={0},bo=0,no=0,ze=0,nz=0,qu=0,ax=0,ne=0,re=0,sy=0,in=0,pe=0,wa=0,se=0,id=0;uint64_t maxulp=0;
 for(int i=0;i<ROLES;++i){struct role *p=&roles[i];for(int m=0;m<2;++m)calls[m]+=p->calls[m];bo+=p->bounded;no+=p->normal;ze+=p->zero;nz+=p->negzero;qu+=p->quadrant;ax+=p->axis;ne+=p->negative;re+=p->repeat;sy+=p->symmetry;in+=p->inputs;pe+=p->peers;wa+=p->waits;se+=p->serial;id+=p->identities;
  for(int g=0;g<PHASES;++g)for(int k=0;k<CASES;++k)for(int m=0;m<2;++m)if(p->ulp[g][k][m]>maxulp)maxulp=p->ulp[g][k][m];}
 ck(calls[0]==96&&calls[1]==96&&bo==192&&no==168&&ze==24&&nz==12&&qu==96&&ax==96&&ne==96&&re==96&&sy==192&&in==192&&pe==192&&wa==12&&se==4&&id==2&&maxulp<=ULP_LIMIT,"counts");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_atan2\",\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"%s\",\"nonRoot\":true,\"floatBits\":32,\"doubleBits\":64,\n",run,sha,u.machine);
 for(int k=0;k<3;++k){rows(1,k);putchar('\n');}
 printf("\"ulpLimit\":%d,\"maxUlp\":%" PRIu64 ",\"atan2\":%d,\"atan2f\":%d,\"bounded\":%d,\"normal\":%d,\"zero\":%d,\"negativeZero\":%d,\"quadrant\":%d,\"axis\":%d,\"negative\":%d,\"repeat\":%d,\"symmetry\":%d,\"inputs\":%d,\"peers\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"creates\":2,\"joins\":2,\"barrierDestroys\":1,\n",ULP_LIMIT,maxulp,calls[0],calls[1],bo,no,ze,nz,qu,ax,ne,re,sy,in,pe,wa,se,id);
 puts("\"hostAtan2Verified\":true,\"binaryRepresentationVerified\":true,\"boundedFiniteResultsVerified\":true,\"signedZeroVerified\":true,\"quadrantsVerified\":true,\"axesVerified\":true,\"oddYSymmetryVerified\":true,\"reorderedContextsVerified\":true,\"ownedInputsPreserved\":true,\"ownedPeersPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidAtan2Executed\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"bothZeroTested\":false,\"nanTested\":false,\"infinityTested\":false,\"subnormalTested\":false,\"extremeRatioTested\":false,\"fenvMutationTested\":false,\"exceptionFlagsMeasured\":false,\"sharedMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_atan2_oracle_pass\"}");
 return 0;
}
