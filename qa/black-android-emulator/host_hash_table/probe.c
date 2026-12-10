#define _GNU_SOURCE
#include <pthread.h>
#include <search.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>

enum { ROLES=3, TABLES=2, KEYS=4, PHASES=2 };
struct role {
    int index;
    pthread_t self;
    int rows[PHASES][TABLES][KEYS],duplicate_rows[PHASES][TABLES];
    int tables,enters,enter_checks,finds,find_checks,duplicates,duplicate_checks,destroys,waits,serial,identities;
};
static struct role roles[ROLES];
static pthread_barrier_t gate;
static const char *const labels[KEYS]={"alpha","beta","gamma","delta"};
static int value_for(int r,int g,int t,int k){return 100*(r+1)+20*g+10*t+k+1;}
static int chosen_key(int r,int g,int t){return (r+g+t)%KEYS;}
static int insertion_key(int r,int g,int t,int j){return (j+r+g+t)%KEYS;}
static int lookup_key(int r,int g,int t,int j){return (KEYS-1-j+r+g+t)%KEYS;}
static void ck(int ok,const char *stage){
    if(!ok){fprintf(stderr,"host_hash_table_failed:%s\n",stage);exit(EXIT_FAILURE);}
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
        struct hsearch_data tables[TABLES]={0};
        char keys[TABLES][KEYS][8],queries[KEYS][8],dup_keys[TABLES][8];
        int data[TABLES][KEYS],alternate[TABLES];
        for(int k=0;k<KEYS;++k){
            ck(strlen(labels[k])<sizeof queries[k],"key_size");
            strcpy(queries[k],labels[k]);
        }
        for(int t=0;t<TABLES;++t){
            ck(hcreate_r(11,&tables[t])!=0,"table_create");++p->tables;
            for(int k=0;k<KEYS;++k){
                strcpy(keys[t][k],labels[k]);data[t][k]=value_for(p->index,g,t,k);
            }
            for(int j=0;j<KEYS;++j){
                int k=insertion_key(p->index,g,t,j);
                ENTRY item={keys[t][k],&data[t][k]},*result=NULL;
                ck(hsearch_r(item,ENTER,&result,&tables[t])!=0,"enter");++p->enters;
                ck(result!=NULL&&strcmp(result->key,labels[k])==0&&result->data==&data[t][k]&&*(int *)result->data==value_for(p->index,g,t,k),"enter_identity");
                ++p->enter_checks;
            }
        }
        rendezvous(p);
        for(int t=0;t<TABLES;++t){
            int k=chosen_key(p->index,g,t);
            strcpy(dup_keys[t],labels[k]);alternate[t]=value_for(p->index,g,t,k)+1000;
            ENTRY duplicate={dup_keys[t],&alternate[t]},*result=NULL;
            ck(hsearch_r(duplicate,ENTER,&result,&tables[t])!=0,"duplicate_enter");++p->duplicates;
            ck(result!=NULL&&strcmp(result->key,labels[k])==0&&result->data==&data[t][k]&&*(int *)result->data==value_for(p->index,g,t,k),"duplicate_preserves_original");
            p->duplicate_rows[g][t]=*(int *)result->data;++p->duplicate_checks;
        }
        rendezvous(p);
        for(int t=0;t<TABLES;++t){
            for(int j=0;j<KEYS;++j){
                int k=lookup_key(p->index,g,t,j);
                ENTRY query={queries[k],NULL},*result=NULL;
                ck(hsearch_r(query,FIND,&result,&tables[t])!=0,"present_find");++p->finds;
                ck(result!=NULL&&strcmp(result->key,labels[k])==0&&result->data==&data[t][k]&&*(int *)result->data==value_for(p->index,g,t,k),"find_identity");
                p->rows[g][t][k]=*(int *)result->data;++p->find_checks;
            }
        }
        if(ids!=NULL&&g==0){
            for(int j=0;j<ROLES-1;++j){ck(pthread_equal(ids[j],roles[j+1].self)!=0,"worker_identity");++p->identities;}
        }
        rendezvous(p);
        for(int t=0;t<TABLES;++t){hdestroy_r(&tables[t]);++p->destroys;}
    }
}
static void *worker(void *arg){run_role(arg,NULL);return NULL;}
static void print_rows(int observed,int duplicate){
    printf("\"%s%sRows\":[",observed?"observed":"expected",duplicate?"Duplicate":"Value");
    for(int r=0;r<ROLES;++r){
        printf("%s[",r?",":"");
        for(int g=0;g<PHASES;++g){
            printf("%s[",g?",":"");
            for(int t=0;t<TABLES;++t){
                if(t)putchar(',');
                if(duplicate){
                    printf("%d",observed?roles[r].duplicate_rows[g][t]:value_for(r,g,t,chosen_key(r,g,t)));
                }else{
                    putchar('[');
                    for(int k=0;k<KEYS;++k)printf("%s%d",k?",":"",observed?roles[r].rows[g][t][k]:value_for(r,g,t,k));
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
    REF(value_for(0,0,0,0)==101);
    REF(value_for(0,0,1,3)==114);
    REF(value_for(2,1,1,3)==334);
    REF(chosen_key(0,0,0)==0&&chosen_key(0,0,1)==1);
    REF(chosen_key(2,1,1)==0);
    REF(insertion_key(0,0,0,0)==0&&insertion_key(0,0,0,3)==3);
    REF(lookup_key(0,0,0,0)==3&&lookup_key(0,0,0,3)==0);
    REF(strcmp(labels[0],labels[1])!=0&&strcmp(labels[2],labels[3])!=0);
    REF(ROLES*PHASES*TABLES==12);
    REF(ROLES*PHASES*TABLES*KEYS==48);
    REF(ROLES*PHASES*3==18);
    REF(PHASES*3==6);
    #undef REF
    printf("{\"fixtureAssertions\":%d,\"oracleSelfTestPassed\":true,\"hostHashTableExecuted\":false,",n);
    print_rows(0,0);print_rows(0,1);
    puts("\"expectedCreates\":2,\"expectedJoins\":2,\"expectedTables\":12,\"expectedEnters\":48,\"expectedEnterChecks\":48,\"expectedFinds\":48,\"expectedFindChecks\":48,\"expectedDuplicates\":12,\"expectedDuplicateChecks\":12,\"expectedDestroys\":12,\"expectedWaits\":18,\"expectedSerialReturns\":6,\"expectedIdentities\":2,\"expectedBarrierDestroys\":1}");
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
        t.tables+=p->tables;t.enters+=p->enters;t.enter_checks+=p->enter_checks;t.finds+=p->finds;t.find_checks+=p->find_checks;
        t.duplicates+=p->duplicates;t.duplicate_checks+=p->duplicate_checks;t.destroys+=p->destroys;t.waits+=p->waits;t.serial+=p->serial;t.identities+=p->identities;
        for(int g=0;g<PHASES;++g)for(int h=0;h<TABLES;++h){
            ck(p->duplicate_rows[g][h]==value_for(r,g,h,chosen_key(r,g,h)),"duplicate_row");
            for(int k=0;k<KEYS;++k)ck(p->rows[g][h][k]==value_for(r,g,h,k),"value_row");
        }
    }
    ck(creates==2&&joins==2&&barrier_destroys==1&&t.identities==2,"lifecycle_counts");
    ck(t.tables==12&&t.enters==48&&t.enter_checks==48&&t.finds==48&&t.find_checks==48&&t.duplicates==12&&t.duplicate_checks==12&&t.destroys==12&&t.waits==18&&t.serial==6,"observation_counts");
    const char *run=getenv("GITHUB_RUN_ID"),*sha=getenv("GITHUB_SHA");
    printf("{\n\"schema\":1,\"evidenceKind\":\"host_linux_owned_hash_table\",\n");
    printf("\"run\":\"%s\",\"sourceRevision\":\"%s\",\"hostMachine\":\"x86_64\",\"nonRoot\":true,\n",run?run:"local",sha?sha:"local");
    print_rows(1,0);putchar('\n');print_rows(1,1);putchar('\n');
    printf("\"creates\":%d,\"joins\":%d,\"tables\":%d,\"enters\":%d,\"enterChecks\":%d,\"finds\":%d,\"findChecks\":%d,\"duplicates\":%d,\"duplicateChecks\":%d,\"destroys\":%d,\"waits\":%d,\"serialReturns\":%d,\"identities\":%d,\"barrierDestroys\":%d,\n",creates,joins,t.tables,t.enters,t.enter_checks,t.finds,t.find_checks,t.duplicates,t.duplicate_checks,t.destroys,t.waits,t.serial,t.identities,barrier_destroys);
    puts("\"hostHashTableVerified\":true,\"ownedTableIsolationVerified\":true,\"presentKeyLookupVerified\":true,\"equalStringDifferentStorageVerified\":true,\"duplicateEnterPreservesDataVerified\":true,\"allOwnedTablesDestroyed\":true,\"cleanupError\":false,");
    puts("\"androidHashTableExecuted\":false,\"emulatorExecuted\":false,\"guestBootObserved\":false,\"nativeArm64Verified\":false,\"physicalPhonePairVerified\":false,\"sharedGameplayVerified\":false,\"historicalRootCauseVerified\":false,");
    puts("\"absentKeysTested\":false,\"tableExhaustionTested\":false,\"collisionBehaviorVerified\":false,\"allocationReclamationMeasured\":false,\"sharedTableMutationTested\":false,\"invalidArgumentsTested\":false,\"deniedOperationsTested\":false,\"timingPerformanceVerified\":false,\"rawThreadIdsRetained\":false,\"rawAddressesRetained\":false,");
    puts("\"externalNetworkUsed\":false,\"privateAssetsUsed\":false,\"permissionsChanged\":false,\"packageInstallAttempted\":false,\"sdkProvisionAttempted\":false,\"stage\":\"complete\",\"outcome\":\"host_hash_table_oracle_pass\"\n}");
    return 0;
}
