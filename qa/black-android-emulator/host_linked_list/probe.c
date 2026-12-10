#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <search.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, LISTS=2, N=4, OPS=10 };
/* insque/remque require the next/previous pointers as the first two members. */
struct node { struct node *next,*prev; int payload; };
struct list { struct node nodes[N]; };
struct action { int insert,node,after; };
static const struct action actions[OPS]={
 {1,0,-1},{1,1,0},{1,2,0},{1,3,1},{0,2,-1},
 {0,0,-1},{1,2,1},{0,3,-1},{0,2,-1},{0,1,-1}
};
static const int sizes[OPS]={1,2,3,4,3,2,3,2,1,0};
static const int orders[OPS][N]={
 {0,-1,-1,-1},{0,1,-1,-1},{0,2,1,-1},{0,2,1,3},
 {0,1,3,-1},{1,3,-1,-1},{1,2,3,-1},{1,2,-1,-1},{1,-1,-1,-1},{-1,-1,-1,-1}
};
struct lab_list_role {
 int index; pthread_t self;
 int forward[PHASES][LISTS][OPS][N],backward[PHASES][LISTS][OPS][N];
 int inserts,removes,reinsertions,forward_checks,backward_checks,link_checks,payload_checks,peer_checks,empty_checks,waits,serial,identities;
};
static struct lab_list_role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
 if(!ok){fprintf(stderr,"host_linked_list_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int identity(int b,int n){return n<0?-1:(b==0?n:N-1-n);}
static int payload(int r,int g,int b,int n){return 1000+100*r+20*g+10*b+n;}
static int id(const struct list *l,const struct node *p){
 if(p==NULL)return -1;
 for(int n=0;n<N;++n)if(p==&l->nodes[n])return n;
 ck(0,"foreign_pointer");return -1;
}
static void seed(struct list *l,int r,int g,int b){
 for(int n=0;n<N;++n)l->nodes[n]=(struct node){NULL,NULL,payload(r,g,b,n)};
}
static int unchanged(const struct list *a,const struct list *b){
 for(int n=0;n<N;++n)
  if(a->nodes[n].next!=b->nodes[n].next||a->nodes[n].prev!=b->nodes[n].prev||a->nodes[n].payload!=b->nodes[n].payload)return 0;
 return 1;
}
static void rendezvous(struct lab_list_role *p){
 int rc=pthread_barrier_wait(&gate);ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
 ++p->waits;if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void observe(struct lab_list_role *p,struct list *l,const int active[N],int g,int b,int op){
 int head=-1,tail=-1,nactive=0,heads=0,tails=0;
 for(int n=0;n<N;++n)if(active[n]){
  ++nactive;
  if(l->nodes[n].prev==NULL){head=n;++heads;}
  if(l->nodes[n].next==NULL){tail=n;++tails;}
 }
 int size=sizes[op];
 ck(nactive==size&&heads==(size!=0)&&tails==(size!=0),"list_endpoints");
 struct node *f=head<0?NULL:&l->nodes[head],*q=tail<0?NULL:&l->nodes[tail];
 for(int i=0;i<N;++i){
  int wantf=i<size?identity(b,orders[op][i]):-1;
  int wantq=i<size?identity(b,orders[op][size-1-i]):-1;
  int fi=id(l,f),qi=id(l,q);
  ck(fi==wantf,"forward_order");++p->forward_checks;
  ck(qi==wantq,"backward_order");++p->backward_checks;
  p->forward[g][b][op][i]=fi;p->backward[g][b][op][i]=qi;
  if(f)f=f->next;
  if(q)q=q->prev;
 }
 ck(f==NULL&&q==NULL,"terminated_traversal");
 for(int i=0;i<size;++i){
  int cur=identity(b,orders[op][i]);
  int prev=i==0?-1:identity(b,orders[op][i-1]);
  int next=i+1==size?-1:identity(b,orders[op][i+1]);
  ck(id(l,l->nodes[cur].prev)==prev,"previous_link");++p->link_checks;
  ck(id(l,l->nodes[cur].next)==next,"next_link");++p->link_checks;
 }
 if(size==0){ck(head==-1&&tail==-1,"empty_list");++p->empty_checks;}
 for(int n=0;n<N;++n){
  ck(l->nodes[n].payload==payload(p->index,g,b,n),"payload");++p->payload_checks;
 }
}
static void run_role(struct lab_list_role *p,const pthread_t *ids){
 p->self=pthread_self();
 for(int g=0;g<PHASES;++g){
  struct list l[LISTS];int active[LISTS][N]={{0}};
  for(int b=0;b<LISTS;++b)seed(&l[b],p->index,g,b);
  rendezvous(p);
  for(int op=0;op<OPS;++op)for(int b=0;b<LISTS;++b){
   struct list peer=l[1-b];
   const struct action *a=&actions[op];
   int n=identity(b,a->node),after=identity(b,a->after);
   struct node *v=&l[b].nodes[n];
   if(a->insert){
    ck(!active[b][n]&&(after<0||active[b][after]),"insert_membership");
    if(after<0)for(int k=0;k<N;++k)ck(!active[b][k],"empty_before_initial_insert");
    /* Removed-node link values are unspecified: reset explicitly before reuse. */
    v->next=NULL;v->prev=NULL;
    insque(v,after<0?NULL:&l[b].nodes[after]);active[b][n]=1;++p->inserts;
    if(op==6)++p->reinsertions;
   }else{
    ck(active[b][n],"remove_membership");
    remque(v);active[b][n]=0;++p->removes;
   }
   observe(p,&l[b],active[b],g,b,op);
   ck(unchanged(&l[1-b],&peer),"peer_preserved");++p->peer_checks;
  }
  rendezvous(p);
  if(ids!=NULL&&g==0)for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
 }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int reverse){
 printf("\"%s%sRows\":[",observed?"observed":"expected",reverse?"Backward":"Forward");
 for(int r=0;r<ROLES;++r){
  printf("%s[",r?",":"");
  for(int g=0;g<PHASES;++g){
   printf("%s[",g?",":"");
   for(int b=0;b<LISTS;++b){
    printf("%s[",b?",":"");
    for(int op=0;op<OPS;++op){
     printf("%s[",op?",":"");
     for(int i=0;i<N;++i){
      int v=i<sizes[op]?identity(b,orders[op][reverse?sizes[op]-1-i:i]):-1;
      if(observed)v=reverse?roles[r].backward[g][b][op][i]:roles[r].forward[g][b][op][i];
      printf("%s%d",i?",":"",v);
     }
     putchar(']');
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
 int n=0,sz=0,sequence[N]={0},sum=0;
 #define REF(x) do{ck((x),"reference");++n;}while(0)
 for(int op=0;op<OPS;++op){
  const struct action *a=&actions[op];
  if(a->insert){
   int at=0;
   if(a->after>=0){while(at<sz&&sequence[at]!=a->after)++at;ck(at<sz,"reference_predecessor");++at;}
   ck(sz<N,"reference_capacity");
   for(int i=sz;i>at;--i)sequence[i]=sequence[i-1];
   sequence[at]=a->node;++sz;
  }else{
   int at=0;while(at<sz&&sequence[at]!=a->node)++at;ck(at<sz,"reference_member");
   for(int i=at;i+1<sz;++i)sequence[i]=sequence[i+1];
   --sz;
  }
  int ok=sz==sizes[op];for(int i=0;i<N;++i)if((i<sz?sequence[i]:-1)!=orders[op][i])ok=0;
  REF(ok);sum+=sz;
 }
 REF(sum==21&&sz==0);
 REF(ROLES*PHASES*LISTS*OPS==120&&identity(1,0)==3&&identity(1,-1)==-1);
 #undef REF
 printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostLinkedListExecuted\":false,",n);
 print_rows(0,0);print_rows(0,1);
 puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedInserts\":60,\"expectedRemoves\":60,\"expectedReinsertions\":12,\"expectedForwardChecks\":480,\"expectedBackwardChecks\":480,\"expectedLinkChecks\":504,\"expectedPayloadChecks\":480,\"expectedPeerChecks\":120,\"expectedEmptyChecks\":12,\"expectedWaits\":12,\"expectedSerialReturns\":4,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
 struct lab_list_role t={0};
 for(int r=0;r<ROLES;++r){
  struct lab_list_role *p=&roles[r];
  #define ADD(x) t.x+=p->x
  ADD(inserts);ADD(removes);ADD(reinsertions);ADD(forward_checks);ADD(backward_checks);ADD(link_checks);ADD(payload_checks);ADD(peer_checks);ADD(empty_checks);ADD(waits);ADD(serial);ADD(identities);
  #undef ADD
 }
 ck(creates==2&&joins==2&&destroys==1&&t.identities==2&&t.waits==12&&t.serial==4,"lifecycle");
 ck(t.inserts==60&&t.removes==60&&t.reinsertions==12&&t.forward_checks==480&&t.backward_checks==480&&t.link_checks==504&&t.payload_checks==480&&t.peer_checks==120&&t.empty_checks==12,"observation_counts");
 const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
 printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_linked_list\",\n");
 printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
 print_rows(1,0);putchar('\n');print_rows(1,1);putchar('\n');
 printf("\"creates\":%d,\"joins\":%d,\"inserts\":%d,\"removes\":%d,\"reinsertions\":%d,\"forwardChecks\":%d,\"backwardChecks\":%d,\"linkChecks\":%d,\"payloadChecks\":%d,\"peerChecks\":%d,\"emptyChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.inserts,t.removes,t.reinsertions,t.forward_checks,t.backward_checks,t.link_checks,t.payload_checks,t.peer_checks,t.empty_checks,t.waits,t.serial,t.identities,destroys);
 puts("\"hostLinkedListVerified\":true,\"forwardBackwardVerified\":true,\"headMiddleTailRemovalVerified\":true,\"reinsertionVerified\":true,\"liveLinksVerified\":true,\"payloadsPreserved\":true,\"ownedPeerPreserved\":true,\"allListsEmptyVerified\":true,\"allWorkersRetired\":true,\"cleanupError\":false,");
 puts("\"androidLinkedListExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
 puts("\"invalidPointerTested\":false,\"invalidMembershipTested\":false,\"removedLinkValuesAsserted\":false,\"circularListTested\":false,\"sharedListMutationTested\":false,\"performanceMeasured\":false,\"deniedOperationsTested\":false,\"rawThreadIdsRetained\":false,\"rawMemoryAddressesRetained\":false,");
 puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_linked_list_oracle_pass\"\n}");
 return 0;
}
