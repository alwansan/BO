#define _GNU_SOURCE
#include <pthread.h>
#include <search.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=2, ITEMS=5 };
struct entry { int key,payload,retired; };
struct walk_context { struct entry *entries; int removed,count,values[ITEMS]; };
struct role {
    int index;
    pthread_t self;
    int before[PHASES][ITEMS],after[PHASES][ITEMS-1],removed[PHASES],retired[PHASES][ITEMS];
    int trees,inserts,insert_checks,duplicates,duplicate_checks,finds,find_checks,deletes,absence_checks;
    int walks,walk_checks,destroys,retired_checks,deleted_exclusions,waits,serial,identities;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_search_tree_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int value_for(int r,int g,int key){return 100*(r+1)+10*g+key+1;}
static int removed_key(int r,int g){return (r+2*g)%ITEMS;}
static int duplicate_key(int r,int g){return (r+2*g+1)%ITEMS;}
static int compare(const void *a,const void *b){
    const struct entry *x=a,*y=b;
    return (x->key>y->key)-(x->key<y->key);
}
static const struct entry *item(const void *node){
    ck(node!=NULL,"present_node");
    return *(const void *const *)node;
}
static void visit(const void *node,VISIT kind,void *opaque){
    if(kind!=postorder&&kind!=leaf)return;
    struct walk_context *w=opaque;
    const struct entry *e=item(node);
    ck(e!=NULL&&e->key>=0&&e->key<ITEMS&&e->key!=w->removed,"walk_key");
    ck(e==&w->entries[e->key]&&e->payload==w->entries[e->key].payload&&!e->retired,"walk_payload");
    ck(w->count<ITEMS,"walk_bound");
    if(w->count>0)ck(w->values[w->count-1]<e->payload,"inorder");
    w->values[w->count++]=e->payload;
}
static void check_walk(struct role *p,void *root,struct entry entries[ITEMS],int removed,int *row){
    struct walk_context w={.entries=entries,.removed=removed};
    twalk_r(root,visit,&w);++p->walks;
    ck(w.count==ITEMS-(removed>=0),"walk_count");
    int slot=0;
    for(int k=0;k<ITEMS;++k){
        if(k==removed)continue;
        ck(w.values[slot]==entries[k].payload,"walk_order");
        row[slot]=w.values[slot];++slot;++p->walk_checks;
    }
}
static void retire_entry(void *opaque){
    struct entry *e=opaque;
    ck(e!=NULL&&!e->retired,"retire_once");
    e->retired=1;
}
static void rendezvous(struct role *p){
    int rc=pthread_barrier_wait(&gate);
    ck(rc==0||rc==PTHREAD_BARRIER_SERIAL_THREAD,"barrier_wait");
    ++p->waits;
    if(rc==PTHREAD_BARRIER_SERIAL_THREAD)++p->serial;
}
static void run_role(struct role *p,const pthread_t *ids){
    p->self=pthread_self();
    for(int g=0;g<PHASES;++g){
        int r=p->index,removed=removed_key(r,g);
        struct entry entries[ITEMS];
        void *root=NULL;
        for(int k=0;k<ITEMS;++k)entries[k]=(struct entry){k,value_for(r,g,k),0};
        ++p->trees;
        for(int j=0;j<ITEMS;++j){
            int k=(2*j+r+g)%ITEMS;
            const struct entry *e=item(tsearch(&entries[k],&root,compare));
            ++p->inserts;
            ck(e==&entries[k]&&e->payload==value_for(r,g,k),"insert_identity");++p->insert_checks;
        }
        int d=duplicate_key(r,g);
        struct entry duplicate={d,value_for(r,g,d)+1000,0};
        const struct entry *e=item(tsearch(&duplicate,&root,compare));
        ++p->duplicates;
        ck(e==&entries[d]&&e->payload==value_for(r,g,d)&&!duplicate.retired,"duplicate_preserved");++p->duplicate_checks;
        rendezvous(p);
        for(int k=0;k<ITEMS;++k){
            struct entry query={k,0,0};
            e=item(tfind(&query,&root,compare));++p->finds;
            ck(e==&entries[k]&&e->payload==value_for(r,g,k),"initial_lookup");++p->find_checks;
        }
        check_walk(p,root,entries,-1,p->before[g]);
        rendezvous(p);
        struct entry query={removed,0,0};
        /* The return value may be a dangling pointer if the root is removed. Never inspect it. */
        (void)tdelete(&query,&root,compare);++p->deletes;
        ck(tfind(&query,&root,compare)==NULL,"deleted_key_absent");++p->absence_checks;
        p->removed[g]=removed;
        for(int k=0;k<ITEMS;++k){
            if(k==removed)continue;
            query.key=k;
            e=item(tfind(&query,&root,compare));++p->finds;
            ck(e==&entries[k]&&e->payload==value_for(r,g,k),"retained_lookup");++p->find_checks;
        }
        check_walk(p,root,entries,removed,p->after[g]);
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
        tdestroy(root,retire_entry);root=NULL;++p->destroys;
        for(int k=0;k<ITEMS;++k){
            ck(entries[k].payload==value_for(r,g,k),"payload_preserved");
            ck(entries[k].retired==(k!=removed),"retirement_membership");
            p->retired[g][k]=entries[k].retired;
            if(k==removed)++p->deleted_exclusions;else ++p->retired_checks;
        }
        ck(!duplicate.retired,"duplicate_not_owned");
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int kind){
    const char *name=kind==0?"BeforeRows":kind==1?"AfterRows":kind==2?"RemovedRows":"RetiredRows";
    printf("\"%s%s\":[",observed?"observed":"expected",name);
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g){
            if(g)putchar(',');
            int removed=removed_key(r,g);
            if(kind==2){printf("%d",observed?roles[r].removed[g]:removed);continue;}
            putchar('[');
            int j=0;
            for(int k=0;k<ITEMS;++k){
                if(kind==1&&k==removed)continue;
                int v=kind==3?(observed?roles[r].retired[g][k]:k!=removed):
                    kind==1?(observed?roles[r].after[g][j]:value_for(r,g,k)):
                    (observed?roles[r].before[g][j]:value_for(r,g,k));
                printf("%s%d",j?",":"",v);++j;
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
    REF(value_for(0,0,0)==101&&value_for(2,1,4)==315);
    REF(removed_key(0,0)==0&&removed_key(0,1)==2);
    REF(removed_key(1,0)==1&&removed_key(1,1)==3);
    REF(removed_key(2,0)==2&&removed_key(2,1)==4);
    REF(duplicate_key(2,1)==0);
    REF(compare(&(struct entry){1,50,0},&(struct entry){1,60,0})==0);
    REF(compare(&(struct entry){0,100,0},&(struct entry){4,0,0})<0);
    REF(ROLES*PHASES==6);
    REF(ROLES*PHASES*ITEMS==30);
    REF(ROLES*PHASES*(2*ITEMS-1)==54);
    REF(ROLES*PHASES*(ITEMS-1)==24);
    REF(ROLES*PHASES*3==18);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostSearchTreeExecuted\":false,",n);
    for(int k=0;k<4;++k)print_rows(0,k);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedTrees\":6,\"expectedInserts\":30,\"expectedInsertChecks\":30,\"expectedDuplicates\":6,\"expectedDuplicateChecks\":6,\"expectedFinds\":54,\"expectedFindChecks\":54,\"expectedDeletes\":6,\"expectedAbsenceChecks\":6,\"expectedWalks\":12,\"expectedWalkChecks\":54,\"expectedDestroys\":6,\"expectedRetiredChecks\":24,\"expectedDeletedExclusions\":6,\"expectedWaits\":18,\"expectedSerialReturns\":6,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,barrier_destroys=0;
    pthread_t ids[ROLES-1];
    for(int r=0;r<ROLES;++r)roles[r].index=r;
    for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++barrier_destroys;
    struct role t={0};
    for(int r=0;r<ROLES;++r){
        struct role *p=&roles[r];
        t.trees+=p->trees;t.inserts+=p->inserts;t.insert_checks+=p->insert_checks;t.duplicates+=p->duplicates;t.duplicate_checks+=p->duplicate_checks;
        t.finds+=p->finds;t.find_checks+=p->find_checks;t.deletes+=p->deletes;t.absence_checks+=p->absence_checks;t.walks+=p->walks;t.walk_checks+=p->walk_checks;
        t.destroys+=p->destroys;t.retired_checks+=p->retired_checks;t.deleted_exclusions+=p->deleted_exclusions;t.waits+=p->waits;t.serial+=p->serial;t.identities+=p->identities;
    }
    ck(creates==2&&joins==2&&barrier_destroys==1&&t.identities==2,"lifecycle_counts");
    ck(t.trees==6&&t.inserts==30&&t.insert_checks==30&&t.duplicates==6&&t.duplicate_checks==6&&t.finds==54&&t.find_checks==54&&t.deletes==6&&t.absence_checks==6&&t.walks==12&&t.walk_checks==54&&t.destroys==6&&t.retired_checks==24&&t.deleted_exclusions==6&&t.waits==18&&t.serial==6,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_search_tree\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    for(int k=0;k<4;++k){print_rows(1,k);putchar('\n');}
    printf("\"creates\":%d,\"joins\":%d,\"trees\":%d,\"inserts\":%d,\"insertChecks\":%d,\"duplicates\":%d,\"duplicateChecks\":%d,\"finds\":%d,\"findChecks\":%d,\"deletes\":%d,\"absenceChecks\":%d,\"walks\":%d,\"walkChecks\":%d,\"destroys\":%d,\"retiredChecks\":%d,\"deletedExclusions\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.trees,t.inserts,t.insert_checks,t.duplicates,t.duplicate_checks,t.finds,t.find_checks,t.deletes,t.absence_checks,t.walks,t.walk_checks,t.destroys,t.retired_checks,t.deleted_exclusions,t.waits,t.serial,t.identities,barrier_destroys);
    puts("\"hostSearchTreeVerified\":true,\"ownedTreeIsolationVerified\":true,\"duplicatePreservationVerified\":true,\"presentKeyDeletionVerified\":true,\"inorderTraversalVerified\":true,\"remainingRetirementCallbacksVerified\":true,\"allOwnedTreesDestroyed\":true,\"cleanupError\":false,");
    puts("\"androidSearchTreeExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"treeShapeVerified\":false,\"balancingVerified\":false,\"allocationReclamationMeasured\":false,\"sharedTreeMutationTested\":false,\"invalidArgumentsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_search_tree_oracle_pass\"\n}");
    return 0;
}
