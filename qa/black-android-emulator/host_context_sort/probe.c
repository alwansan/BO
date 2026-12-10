#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, PHASES=3, ITEMS=5 };
struct entry {int id,key[2],payload;};
struct context {int base,field,descending,calls;};
struct query {int value;struct context *ctx;int *calls;};
struct role {
    int index;
    pthread_t self;
    int modes[PHASES],sorted[PHASES][ITEMS],found[PHASES][ITEMS],sort_calls[PHASES],search_calls[PHASES];
    int sorts,searches,sort_checks,search_checks,preservation_checks,waits,serial,identities;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_context_sort_failed:%s\n",stage);exit(EXIT_FAILURE);}
}
static int field_for(int r,int g){return (r+g)%2;}
static int descending_for(int r,int g){return (r+g/2)%2;}
static int rank_for(int id,int field){return field==0?(2*id+1)%ITEMS:(3*id+2)%ITEMS;}
static int mode_for(int r,int g){return 2*field_for(r,g)+descending_for(r,g);}
static int query_id(int r,int g,int j){return (2*j+r+g)%ITEMS;}
static int wanted_id(int r,int g,int slot){
    int field=field_for(r,g),rank=descending_for(r,g)?ITEMS-1-slot:slot;
    for(int id=0;id<ITEMS;++id)if(rank_for(id,field)==rank)return id;
    ck(0,"reference_rank");return -1;
}
static struct entry make_entry(int base,int id){
    struct entry e={id,{base+rank_for(id,0),base+50+rank_for(id,1)},base+70+id};
    return e;
}
static int valid_entry(const struct entry *e,int base){
    if(e->id<0||e->id>=ITEMS)return 0;
    struct entry want=make_entry(base,e->id);
    return e->key[0]==want.key[0]&&e->key[1]==want.key[1]&&e->payload==want.payload;
}
static int order(int a,int b,int descending){
    int sign=(a>b)-(a<b);
    return descending?-sign:sign;
}
static int compare_records(const void *a,const void *b,void *opaque){
    const struct entry *x=a,*y=b;
    struct context *c=opaque;
    ck(c->field>=0&&c->field<2&&(c->descending==0||c->descending==1),"sort_context");
    ck(valid_entry(x,c->base)&&valid_entry(y,c->base),"comparator_records");
    ++c->calls;
    return order(x->key[c->field],y->key[c->field],c->descending);
}
static int compare_query(const void *key,const void *item){
    const struct query *q=key;
    const struct entry *e=item;
    struct context *c=q->ctx;
    ck(valid_entry(e,c->base),"search_record");
    ++*q->calls;
    return order(q->value,e->key[c->field],c->descending);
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
        int r=p->index,base=100*(r+1)+10*g;
        struct context c={base,field_for(r,g),descending_for(r,g),0};
        struct entry entries[ITEMS],saved[ITEMS];
        for(int j=0;j<ITEMS;++j)entries[j]=make_entry(base,(j+r+g)%ITEMS);
        p->modes[g]=mode_for(r,g);
        rendezvous(p);
        qsort_r(entries,ITEMS,sizeof entries[0],compare_records,&c);++p->sorts;
        ck(c.calls>0&&c.base==base&&c.field==field_for(r,g)&&c.descending==descending_for(r,g),"sort_context_retained");
        p->sort_calls[g]=c.calls;
        for(int j=0;j<ITEMS;++j){
            ck(valid_entry(&entries[j],base)&&entries[j].id==wanted_id(r,g,j),"sorted_order");
            p->sorted[g][j]=entries[j].id;++p->sort_checks;
            saved[j]=entries[j];
        }
        rendezvous(p);
        int calls=0;
        for(int j=0;j<ITEMS;++j){
            int id=query_id(r,g,j);
            struct entry want=make_entry(base,id);
            struct query q={want.key[c.field],&c,&calls};
            int before=calls;
            const struct entry *e=bsearch(&q,entries,ITEMS,sizeof entries[0],compare_query);
            ++p->searches;
            ck(calls>before&&e!=NULL&&valid_entry(e,base)&&e->id==id,"found_record");
            p->found[g][j]=e->id;++p->search_checks;
        }
        p->search_calls[g]=calls;
        for(int j=0;j<ITEMS;++j){
            ck(valid_entry(&entries[j],base)&&entries[j].id==saved[j].id&&entries[j].key[0]==saved[j].key[0]&&entries[j].key[1]==saved[j].key[1]&&entries[j].payload==saved[j].payload,"preserved_sort");
            ++p->preservation_checks;
        }
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_modes(int observed){
    printf("\"%sModes\":[",observed?"observed":"expected");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g)printf("%s%d",g?",":"",observed?roles[r].modes[g]:mode_for(r,g));
        printf("]");
    }
    printf("],");
}
static void print_rows(int observed,int search){
    printf("\"%s%sRows\":[",observed?"observed":"expected",search?"Search":"Sorted");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g){
            printf("%s[",g?",":"");
            for(int j=0;j<ITEMS;++j){
                int v=observed?(search?roles[r].found[g][j]:roles[r].sorted[g][j]):(search?query_id(r,g,j):wanted_id(r,g,j));
                printf("%s%d",j?",":"",v);
            }
            printf("]");
        }
        printf("]");
    }
    printf("],");
}
static void print_calls(int search){
    printf("\"%sComparatorCalls\":[",search?"search":"sort");
    for(int r=0;r<ROLES;++r)printf("%s[%d,%d,%d]",r?",":"",search?roles[r].search_calls[0]:roles[r].sort_calls[0],search?roles[r].search_calls[1]:roles[r].sort_calls[1],search?roles[r].search_calls[2]:roles[r].sort_calls[2]);
    printf("],");
}
static int selftest(void){
    int n=0;
    #define REF(x) do{ck((x),"reference");++n;}while(0)
    REF(mode_for(0,0)==0&&mode_for(0,1)==2&&mode_for(0,2)==1);
    REF(mode_for(1,0)==3&&mode_for(1,1)==1&&mode_for(1,2)==2);
    REF(wanted_id(0,0,0)==2&&wanted_id(0,0,4)==4);
    REF(wanted_id(0,1,0)==1&&wanted_id(0,1,4)==4);
    REF(wanted_id(0,2,0)==4&&wanted_id(0,2,4)==2);
    REF(wanted_id(1,0,0)==4&&wanted_id(1,0,4)==1);
    REF(query_id(0,0,0)==0&&query_id(0,0,4)==3);
    REF(query_id(2,2,0)==4&&query_id(2,2,4)==2);
    REF(ROLES*PHASES==9);
    REF(ROLES*PHASES*ITEMS==45);
    REF(ROLES*PHASES*3==27);
    REF(make_entry(100,0).payload==170&&make_entry(320,4).payload==394);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostContextSortExecuted\":false,",n);
    print_modes(0);print_rows(0,0);print_rows(0,1);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedSorts\":9,\"expectedSearches\":45,\"expectedSortChecks\":45,\"expectedSearchChecks\":45,\"expectedPreservationChecks\":45,\"minimumSortComparatorCallsPerCase\":1,\"minimumSearchComparatorCallsPerCase\":5,\"expectedWaits\":27,\"expectedSerialReturns\":9,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
    return 0;
}
int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"--self-test")==0)return selftest();
    ck(argc==1,"arguments");
    struct utsname u;
    ck(uname(&u)==0&&strcmp(u.machine,"x86_64")==0&&getuid()!=0,"host_scope");
    ck(pthread_barrier_init(&gate,NULL,ROLES)==0,"barrier_init");
    int creates=0,joins=0,destroys=0;
    pthread_t ids[ROLES-1];
    for(int r=0;r<ROLES;++r)roles[r].index=r;
    for(int r=0;r<ROLES-1;++r){ck(pthread_create(&ids[r],NULL,worker,&roles[r+1])==0,"create");++creates;}
    run_role(&roles[0],ids);
    for(int r=0;r<ROLES-1;++r){void *ret=NULL;ck(pthread_join(ids[r],&ret)==0&&ret==NULL,"join");++joins;}
    ck(pthread_barrier_destroy(&gate)==0,"barrier_destroy");++destroys;
    struct role t={0};
    for(int r=0;r<ROLES;++r){
        struct role *p=&roles[r];
        t.sorts+=p->sorts;t.searches+=p->searches;t.sort_checks+=p->sort_checks;t.search_checks+=p->search_checks;t.preservation_checks+=p->preservation_checks;t.waits+=p->waits;t.serial+=p->serial;t.identities+=p->identities;
    }
    ck(creates==2&&joins==2&&destroys==1&&t.identities==2,"lifecycle_counts");
    ck(t.sorts==9&&t.searches==45&&t.sort_checks==45&&t.search_checks==45&&t.preservation_checks==45&&t.waits==27&&t.serial==9,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_context_sort\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_modes(1);putchar('\n');print_rows(1,0);putchar('\n');print_rows(1,1);putchar('\n');
    print_calls(0);putchar('\n');print_calls(1);putchar('\n');
    printf("\"creates\":%d,\"joins\":%d,\"sorts\":%d,\"searches\":%d,\"sortChecks\":%d,\"searchChecks\":%d,\"preservationChecks\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.sorts,t.searches,t.sort_checks,t.search_checks,t.preservation_checks,t.waits,t.serial,t.identities,destroys);
    puts("\"hostContextSortVerified\":true,\"ownedComparatorContextsVerified\":true,\"exactSortOrdersVerified\":true,\"presentKeySearchVerified\":true,\"recordPayloadPreserved\":true,\"allOwnedObjectsRetired\":true,\"cleanupError\":false,");
    puts("\"androidContextSortExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"duplicateKeysTested\":false,\"absentKeysTested\":false,\"sortStabilityVerified\":false,\"simultaneousComparatorExecutionVerified\":false,\"invalidArgumentsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_context_sort_oracle_pass\"\n}");
    return 0;
}
