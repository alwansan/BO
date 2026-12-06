/* Serial bounded offset file mapping in an app-owned cache directory. */
#include <jni.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <stdint.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#if !defined(__aarch64__)
#error This probe is intentionally AArch64 only.
#endif
enum { MACHINE, POINTER_BYTES, UID_MATCHES, PID_MATCHES, PAGE_BYTES, FILE_BYTES, DIR_OWNED, FILE_OWNED, INITIAL_SIZE_VERIFIED, INITIAL_WRITE_BYTES, MAPS, PRIVATE_INITIAL_MATCHES, PRIVATE_INITIAL_HASH, SHARED_INITIAL_MATCHES, SHARED_INITIAL_HASH, PRIVATE_WRITE_BYTES, PRIVATE_MODIFIED_MATCHES, PRIVATE_MODIFIED_HASH, SHARED_AFTER_PRIVATE_MATCHES, SHARED_AFTER_PRIVATE_HASH, FILE_AFTER_PRIVATE_MATCHES, FILE_AFTER_PRIVATE_HASH, PRIVATE_UNMAPPED, OWNER_CLOSED, SHARED_AFTER_CLOSE_MATCHES, SHARED_AFTER_CLOSE_HASH, SHARED_WRITE_BYTES, SHARED_MODIFIED_MATCHES, SHARED_MODIFIED_HASH, SYNC_SUCCEEDED, REOPENED_SAME_FILE, FIRST_PAGE_MATCHES, FIRST_PAGE_HASH, MIDDLE_PAGE_MATCHES, MIDDLE_PAGE_HASH, LAST_PAGE_MATCHES, LAST_PAGE_HASH, EOF_VERIFIED, READER_CLOSED, SHARED_UNMAPPED, UNLINKED, ABSENT_VERIFIED, DIR_CLOSED, CALLER_RETAINED, TID_MATCHES, EVENT_COUNT, FIELD_COUNT };
enum { TRACE_SIZE=19 };
static const char name[]="blacklab-owned-arm-map57.bin";
static unsigned char pattern(unsigned g,size_t i){return (unsigned char)((g*67u+i*13u+(i/17u)*29u)&255u);}
static void fill(unsigned char *b,size_t n,unsigned g){for(size_t i=0;i<n;i++)b[i]=pattern(g,i);}
static int check_bytes(const unsigned char *b,size_t n,unsigned g,jlong *matches,jlong *hash){
    uint32_t h=UINT32_C(2166136261);size_t count=0;
    for(size_t i=0;i<n;i++){unsigned char v=b[i];if(v==pattern(g,i))count++;h=(h^v)*UINT32_C(16777619);}
    *matches=(jlong)count;*hash=(jlong)h;return count==n;
}
static int write_exact(int fd,const unsigned char *b,size_t n,off_t offset){
    size_t done=0;
    while(done<n){ssize_t r=pwrite(fd,b+done,n-done,offset+(off_t)done);if(r<=0)return 0;done+=(size_t)r;}
    return 1;
}
static int read_exact(int fd,unsigned char *b,size_t n,off_t offset){
    size_t done=0;
    while(done<n){ssize_t r=pread(fd,b+done,n-done,offset+(off_t)done);if(r<=0)return 0;done+=(size_t)r;}
    return 1;
}
static int same_file(const struct stat *a,const struct stat *b,uid_t uid,off_t size){
    return S_ISREG(b->st_mode)&&b->st_uid==uid&&b->st_nlink==1&&b->st_size==size&&a->st_dev==b->st_dev&&a->st_ino==b->st_ino;
}
#define CHECK(x) do{if(!(x))goto cleanup;}while(0)
#define MARK(x) do{trace[events++]=(x);}while(0)
JNIEXPORT jlongArray JNICALL Java_org_blacklab_armfilemapprobe_ArmFileMapProbe_observe(JNIEnv *env,jclass clazz,jint uid,jint pid,jint javaTid,jstring cache_dir){
    (void)clazz;
    jlong v[FIELD_COUNT]={0},trace[TRACE_SIZE]={0};int events=0;
    int dirfd=-1,fd=-1,reader=-1,created=0;
    size_t p=0;unsigned char *buf=NULL,*priv=MAP_FAILED,*shared=MAP_FAILED;
    const char *dir=NULL;struct stat ds={0},original={0},st={0};
    pid_t tid=gettid();
    v[MACHINE]=183;v[POINTER_BYTES]=sizeof(void *);v[UID_MATCHES]=getuid()==(uid_t)uid;v[PID_MATCHES]=getpid()==(pid_t)pid;
    long page=sysconf(_SC_PAGESIZE);
    v[TID_MATCHES]=tid==(pid_t)javaTid;
    CHECK(v[UID_MATCHES]&&v[PID_MATCHES]&&v[TID_MATCHES]&&(page==4096||page==16384)&&cache_dir!=NULL);
    p=(size_t)page;v[PAGE_BYTES]=(jlong)p;MARK(1);
    dir=(*env)->GetStringUTFChars(env,cache_dir,NULL);CHECK(dir!=NULL&&dir[0]=='/');
    dirfd=open(dir,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
    (*env)->ReleaseStringUTFChars(env,cache_dir,dir);dir=NULL;
    CHECK(dirfd>=0&&fstat(dirfd,&ds)==0);
    v[DIR_OWNED]=S_ISDIR(ds.st_mode)&&ds.st_uid==(uid_t)uid;CHECK(v[DIR_OWNED]);MARK(2);
    fd=openat(dirfd,name,O_CREAT|O_EXCL|O_RDWR|O_CLOEXEC|O_NOFOLLOW,0600);
    CHECK(fd>=0);created=1;
    CHECK(fstat(fd,&original)==0);
    v[FILE_OWNED]=S_ISREG(original.st_mode)&&original.st_uid==(uid_t)uid&&original.st_nlink==1&&original.st_size==0;
    CHECK(v[FILE_OWNED]);MARK(3);
    buf=malloc(p);CHECK(buf!=NULL&&ftruncate(fd,(off_t)(3*p))==0);
    const unsigned generations[]={11,21,31};
    for(size_t i=0;i<3;i++){fill(buf,p,generations[i]);CHECK(write_exact(fd,buf,p,(off_t)(i*p)));v[INITIAL_WRITE_BYTES]+=(jlong)p;}
    CHECK(fstat(fd,&st)==0&&same_file(&original,&st,(uid_t)uid,(off_t)(3*p)));
    v[FILE_BYTES]=(jlong)st.st_size;v[INITIAL_SIZE_VERIFIED]=1;MARK(4);
    priv=mmap(NULL,p,PROT_READ|PROT_WRITE,MAP_PRIVATE,fd,(off_t)p);CHECK(priv!=MAP_FAILED);v[MAPS]++;
    shared=mmap(NULL,p,PROT_READ|PROT_WRITE,MAP_SHARED,fd,(off_t)p);CHECK(shared!=MAP_FAILED);v[MAPS]++;
    CHECK(priv!=shared);
    CHECK(check_bytes(priv,p,21,&v[PRIVATE_INITIAL_MATCHES],&v[PRIVATE_INITIAL_HASH]));
    CHECK(check_bytes(shared,p,21,&v[SHARED_INITIAL_MATCHES],&v[SHARED_INITIAL_HASH]));MARK(5);
    fill(priv,p,22);v[PRIVATE_WRITE_BYTES]=(jlong)p;
    CHECK(check_bytes(priv,p,22,&v[PRIVATE_MODIFIED_MATCHES],&v[PRIVATE_MODIFIED_HASH]));MARK(6);
    CHECK(check_bytes(shared,p,21,&v[SHARED_AFTER_PRIVATE_MATCHES],&v[SHARED_AFTER_PRIVATE_HASH]));
    CHECK(read_exact(fd,buf,p,(off_t)p)&&check_bytes(buf,p,21,&v[FILE_AFTER_PRIVATE_MATCHES],&v[FILE_AFTER_PRIVATE_HASH]));MARK(7);
    int rc=munmap(priv,p);priv=MAP_FAILED;v[PRIVATE_UNMAPPED]=rc==0;CHECK(v[PRIVATE_UNMAPPED]);MARK(8);
    rc=close(fd);fd=-1;v[OWNER_CLOSED]=rc==0;CHECK(v[OWNER_CLOSED]);MARK(9);
    CHECK(check_bytes(shared,p,21,&v[SHARED_AFTER_CLOSE_MATCHES],&v[SHARED_AFTER_CLOSE_HASH]));MARK(10);
    fill(shared,p,23);v[SHARED_WRITE_BYTES]=(jlong)p;
    CHECK(check_bytes(shared,p,23,&v[SHARED_MODIFIED_MATCHES],&v[SHARED_MODIFIED_HASH]));MARK(11);
    v[SYNC_SUCCEEDED]=msync(shared,p,MS_SYNC)==0;CHECK(v[SYNC_SUCCEEDED]);MARK(12);
    reader=openat(dirfd,name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);CHECK(reader>=0&&fstat(reader,&st)==0);
    v[REOPENED_SAME_FILE]=same_file(&original,&st,(uid_t)uid,(off_t)(3*p));CHECK(v[REOPENED_SAME_FILE]);MARK(13);
    CHECK(read_exact(reader,buf,p,0)&&check_bytes(buf,p,11,&v[FIRST_PAGE_MATCHES],&v[FIRST_PAGE_HASH]));
    CHECK(read_exact(reader,buf,p,(off_t)p)&&check_bytes(buf,p,23,&v[MIDDLE_PAGE_MATCHES],&v[MIDDLE_PAGE_HASH]));
    CHECK(read_exact(reader,buf,p,(off_t)(2*p))&&check_bytes(buf,p,31,&v[LAST_PAGE_MATCHES],&v[LAST_PAGE_HASH]));
    v[EOF_VERIFIED]=pread(reader,buf,1,(off_t)(3*p))==0;CHECK(v[EOF_VERIFIED]);MARK(14);
    rc=close(reader);reader=-1;v[READER_CLOSED]=rc==0;CHECK(v[READER_CLOSED]);MARK(15);
    rc=munmap(shared,p);shared=MAP_FAILED;v[SHARED_UNMAPPED]=rc==0;CHECK(v[SHARED_UNMAPPED]);MARK(16);
    CHECK(fstatat(dirfd,name,&st,AT_SYMLINK_NOFOLLOW)==0&&same_file(&original,&st,(uid_t)uid,(off_t)(3*p)));
    CHECK(unlinkat(dirfd,name,0)==0);created=0;v[UNLINKED]=1;
    errno=0;v[ABSENT_VERIFIED]=fstatat(dirfd,name,&st,AT_SYMLINK_NOFOLLOW)==-1&&errno==ENOENT;
    CHECK(v[ABSENT_VERIFIED]);MARK(17);
    rc=close(dirfd);dirfd=-1;v[DIR_CLOSED]=rc==0;CHECK(v[DIR_CLOSED]);MARK(18);
    v[CALLER_RETAINED]=tid==gettid()&&getuid()==(uid_t)uid&&getpid()==(pid_t)pid;v[TID_MATCHES]=v[TID_MATCHES]&&gettid()==(pid_t)javaTid;CHECK(v[CALLER_RETAINED]&&v[TID_MATCHES]);MARK(19);
cleanup:
    if(priv!=MAP_FAILED)(void)munmap(priv,p);
    if(shared!=MAP_FAILED)(void)munmap(shared,p);
    if(reader>=0)(void)close(reader);
    if(fd>=0)(void)close(fd);
    if(created&&dirfd>=0&&fstatat(dirfd,name,&st,AT_SYMLINK_NOFOLLOW)==0&&
       st.st_dev==original.st_dev&&st.st_ino==original.st_ino&&S_ISREG(st.st_mode)&&st.st_uid==(uid_t)uid)
       (void)unlinkat(dirfd,name,0);
    if(dirfd>=0)(void)close(dirfd);
    if(dir!=NULL)(*env)->ReleaseStringUTFChars(env,cache_dir,dir);
    free(buf);
    if((*env)->ExceptionCheck(env))return NULL;
    v[EVENT_COUNT]=events;
    jlong out[FIELD_COUNT+TRACE_SIZE];
    for(int i=0;i<FIELD_COUNT;i++)out[i]=v[i];
    for(int i=0;i<TRACE_SIZE;i++)out[FIELD_COUNT+i]=trace[i];
    jlongArray a=(*env)->NewLongArray(env,FIELD_COUNT+TRACE_SIZE);
    if(a!=NULL)(*env)->SetLongArrayRegion(env,a,0,FIELD_COUNT+TRACE_SIZE,out);
    return a;
}
