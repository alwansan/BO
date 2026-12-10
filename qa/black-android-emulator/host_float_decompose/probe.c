#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, CASES=6, SCALE=64, FIELDS=6 };
struct math_case { double x; int mantissa, exponent, integer, fraction, reconstructed, signs; };
/* All inputs/results are exactly representable; mantissa/fraction/reconstructed scaled by 64. */
static const struct math_case fixtures[CASES]={
 {12.5,50,4,12,32,800,0},
 {-0.125,-32,-2,0,-8,-8,15},
 {0.0,0,0,0,0,0,0},
 {-0.0,0,0,0,0,0,15},
 {-13.75,-55,4,-13,-48,-880,15},
 {0.03125,32,-4,0,2,2,0}
};
static double (*volatile decompose)(double,int *)=frexp;
static double (*volatile recompose)(double,int)=ldexp;
static double (*volatile split)(double,double *)=modf;
struct lab_math_role {
 int index; pthread_t self;
 int order[PHASES][CASES],observed[PHASES][CASES][FIELDS];
 int decompositions,reconstructions,splits,field_checks,sign_checks,input_checks,preservation_checks,waits,serial,identities;
};
static struct lab_math_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_float_decompose_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int choose(int r,int g,int j){return (r+2*g+(g==0?j:CASES-1-j))%CASES;}
static int field(int f,int k){
 const struct math_case *c=&fixtures[f];
 const int row[FIELDS]={c->mantissa,c->exponent,c->integer,c->fraction,c->reconstructed,c->signs};
 return row[k];
}
static int signs(double m,double v,double ip,double frac){
 return (signbit(m)?1:0)|(signbit(v)?2:0)|(signbit(ip)?4:0)|(signbit(frac)?8:0);
}
static void rendezvous(struct lab_math_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct lab_math_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  double input[CASES],saved[CASES];
  for(int f=0;f<CASES;++f)input[f]=fixtures[f].x;
  memcpy(saved,input,sizeof input);
  rendezvous(p);
  for(int j=0;j<CASES;++j){
   int f=choose(p->index,g,j);const struct math_case *c=&fixtures[f];
   int exponent=12345;double ip=12345.0;
   double m=decompose(input[f],&exponent);++p->decompositions;
   ck(m==(double)c->mantissa/SCALE&&exponent==c->exponent,"exact_mantissa_exponent");p->field_checks+=2;
   double v=recompose(m,exponent);++p->reconstructions;
   ck(v==input[f]&&v==(double)c->reconstructed/SCALE,"exact_reconstruction");++p->field_checks;
   double frac=split(input[f],&ip);++p->splits;
   ck(ip==(double)c->integer&&frac==(double)c->fraction/SCALE&&ip+frac==input[f],"exact_integral_fraction");p->field_checks+=2;
   int mask=signs(m,v,ip,frac);
   ck(mask==c->signs,"all_four_signs");++p->sign_checks;++p->field_checks;
   ck(memcmp(&input[f],&saved[f],sizeof input[f])==0,"input_preserved");++p->input_checks;
   p->order[g][j]=f;
   int row[FIELDS]={(int)(m*SCALE),exponent,(int)ip,(int)(frac*SCALE),(int)(v*SCALE),mask};
   memcpy(p->observed[g][j],row,sizeof row);
  }
  rendezvous(p);
  ck(memcmp(input,saved,sizeof input)==0,"all_owned_inputs_preserved");++p->preservation_checks;
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int fields){
 printf("\"%s%sRows\":[",observed?"observed":"expected",fields?"Value":"Order");
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int j=0;j<CASES;++j){
    int f=choose(r,g,j);if(j)putchar(',');
    if(!fields)printf("%d",observed?roles[r].order[g][j]:f);
    else{
     putchar('[');
     for(int k=0;k<FIELDS;++k)printf("%s%d",k?",":"",observed?roles[r].observed[g][j][k]:field(f,k));
     putchar(']');
    }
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
 for(int f=0;f<CASES;++f){
  const struct math_case *c=&fixtures[f];
  double v=(double)c->mantissa/SCALE;
  for(int e=0;e<c->exponent;++e)v*=2.0;
  for(int e=0;e>c->exponent;--e)v*=0.5;
  REF(v==c->x&&(double)c->integer+(double)c->fraction/SCALE==c->x&&c->x*SCALE==c->reconstructed);
 }
 REF(fixtures[0].mantissa==50&&fixtures[0].exponent==4);
 REF(fixtures[1].mantissa==-32&&fixtures[1].exponent==-2);
 REF(fixtures[2].signs==0&&fixtures[3].signs==15&&!signbit(fixtures[2].x)&&signbit(fixtures[3].x));
 REF(fixtures[4].mantissa==-55&&fixtures[5].exponent==-4);
 REF(choose(0,0,0)==0&&choose(0,1,0)==1&&choose(0,1,5)==2);
 REF(ROLES*PHASES*CASES==36&&ROLES*PHASES*CASES*FIELDS==216&&ROLES*PHASES*2==12);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostFloatDecomposeExecuted\":false,",n);
 print_rows(0,0);print_rows(0,1);
 puts("\"scale\":64,\"expectedCreates\":2,\"expectedJoins\":2,\"expectedDecompositions\":36,\"expectedReconstructions\":36,\"expectedSplits\":36,\"expectedFieldChecks\":216,\"expectedSignChecks\":36,\"expectedInputChecks\":36,\"expectedPreservationChecks\":6,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
 struct lab_math_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_math_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(decompositions);ADD(reconstructions);ADD(splits);ADD(field_checks);ADD(sign_checks);ADD(input_checks);ADD(preservation_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.decompositions==36&&t.reconstructions==36&&t.splits==36&&t.field_checks==216&&t.sign_checks==36&&t.input_checks==36&&t.preservation_checks==6,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_float_decompose\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 print_rows(1,0);putchar('\n');print_rows(1,1);putchar('\n');
 printf("\"scale\":64,\"creates\":%d,\"joins\":%d,\"decompositions\":%d,\"reconstructions\":%d,\"splits\":%d,\"fieldChecks\":%d,\"signChecks\":%d,\"inputChecks\":%d,\"preservationChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.decompositions,t.reconstructions,t.splits,t.field_checks,t.sign_checks,t.input_checks,t.preservation_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostFloatDecomposeVerified\":true,\"mantissaExponentVerified\":true,\"exactReconstructionVerified\":true,\"integralFractionVerified\":true,\"signedZeroVerified\":true,\"ownedInputsPreserved\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidFloatDecomposeExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"nonfiniteInputTested\":false,\"subnormalInputTested\":false,\"rangeErrorsTested\":false,\"inexactRoundingTested\":false,\"floatingEnvironmentChanged\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_float_decompose_oracle_pass\"\n}");
 return 0;
}
