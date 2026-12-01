/* Owned, bounded UDP diagnostic; only two clean AVD addresses in 10.0.2/24. */
#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

enum { COUNT=4, SERVER_PORT=43183, CLIENT_PORT=43184 };
static int addr(struct sockaddr_in *a,const char *ip,int port) {
    memset(a,0,sizeof(*a)); a->sin_family=AF_INET; a->sin_port=htons(port);
    if(inet_pton(AF_INET,ip,&a->sin_addr)!=1) return 0;
    uint32_t n=ntohl(a->sin_addr.s_addr);
    return (n&0xffffff00u)==0x0a000200u && (n&255u)>=15u && (n&255u)<255u;
}
static int64_t now_ms(void) {
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)) return -1;
    return (int64_t)t.tv_sec*1000+t.tv_nsec/1000000;
}
static int same(const struct sockaddr_in *a,const struct sockaddr_in *b) {
    return a->sin_family==AF_INET && a->sin_addr.s_addr==b->sin_addr.s_addr && a->sin_port==b->sin_port;
}
static int packet(char *buf,size_t size,const char *nonce,char dir,unsigned seq,char kind) {
    return snprintf(buf,size,"BQA1:%s:%c:%u:%c",nonce,dir,seq,kind);
}
static int receive(int fd,char *buf,size_t size,struct sockaddr_in *from,int64_t deadline) {
    while(1) {
        int64_t left=deadline-now_ms();
        if(left<=0) return 0;
        struct pollfd p={.fd=fd,.events=POLLIN};
        int r=poll(&p,1,(int)left);
        if(r<0 && errno==EINTR) continue;
        if(r<=0) return r;
        if(!(p.revents&POLLIN)) return -1;
        socklen_t sl=sizeof(*from);
        ssize_t n=recvfrom(fd,buf,size,0,(struct sockaddr*)from,&sl);
        if(n<0 && errno==EINTR) continue;
        if(n<=0 || sl!=sizeof(*from)) return -1;
        return (int)n;
    }
}
int main(int argc,char **argv) {
    if(argc!=6) return 2;
    int server=!strcmp(argv[1],"server");
    if(!server && strcmp(argv[1],"client")) return 2;
    const char *nonce=argv[4];
    if(strlen(nonce)!=16 || strspn(nonce,"0123456789abcdef")!=16 ||
       strlen(argv[5])!=1 || !strchr("hg",argv[5][0])) return 2;
    char dir=argv[5][0];
    struct sockaddr_in self,peer;
    if(!addr(&self,argv[2],server?SERVER_PORT:CLIENT_PORT) ||
       !addr(&peer,argv[3],server?CLIENT_PORT:SERVER_PORT) ||
       self.sin_addr.s_addr==peer.sin_addr.s_addr) return 2;
    int fd=socket(AF_INET,SOCK_DGRAM|SOCK_CLOEXEC,0);
    if(fd<0) return 3;
    if(bind(fd,(struct sockaddr*)&self,sizeof(self))<0){close(fd);return 3;}
    unsigned sent=0,valid=0,invalid=0,mask=0,ioerr=0;
    if(server) {
        puts("READY"); fflush(stdout);
        int64_t deadline=now_ms()+9000;
        while(valid<COUNT && now_ms()<deadline && invalid<16) {
            char buf[128],q[80],ack[80]; struct sockaddr_in from;
            int n=receive(fd,buf,sizeof(buf),&from,deadline);
            if(n==0) break;
            if(n<0){ioerr++;break;}
            int matched=-1;
            for(unsigned i=0;i<COUNT;i++) {
                int k=packet(q,sizeof(q),nonce,dir,i,'Q');
                if(n==k && !memcmp(buf,q,(size_t)k)) {matched=(int)i;break;}
            }
            if(!same(&from,&peer)||matched<0||(mask&(1u<<(unsigned)matched))){invalid++;continue;}
            mask|=1u<<(unsigned)matched;valid++;
            int k=packet(ack,sizeof(ack),nonce,dir,(unsigned)matched,'A');
            if(sendto(fd,ack,(size_t)k,0,(struct sockaddr*)&peer,sizeof(peer))==k) sent++;
            else ioerr++;
        }
    } else {
        for(unsigned i=0;i<COUNT;i++){
            char q[80],ack[80],buf[128]; struct sockaddr_in from;
            int k=packet(q,sizeof(q),nonce,dir,i,'Q');
            if(sendto(fd,q,(size_t)k,0,(struct sockaddr*)&peer,sizeof(peer))!=k){ioerr++;continue;}
            sent++;
            int expected=packet(ack,sizeof(ack),nonce,dir,i,'A');
            int64_t deadline=now_ms()+1400;
            while(now_ms()<deadline && invalid<16){
                int n=receive(fd,buf,sizeof(buf),&from,deadline);
                if(n==0) break;
                if(n<0){ioerr++;break;}
                if(!same(&from,&peer)||n!=expected||memcmp(buf,ack,(size_t)n)){invalid++;continue;}
                valid++;mask|=1u<<i;break;
            }
        }
    }
    close(fd);
    printf("{\"sent\":%u,\"validReceived\":%u,\"invalidReceived\":%u,\"sequenceMask\":%u,\"ioErrors\":%u}\n",
           sent,valid,invalid,mask,ioerr);
    return 0; /* An observed failure is evidence, not a process failure. */
}
