// Extract only the fixed build manifest into a private directory. No FUSE required.
#define _GNU_SOURCE
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <limits.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
static const struct entry {const char *name; int offset,size,mode,dir;} files[]={
#include "entries.h"
};
int main(int argc,char **argv){
 char self[PATH_MAX],dir[PATH_MAX],app[PATH_MAX],buf[16384];
 int extract=argc==2&&!strcmp(argv[1],"--appimage-extract");
 const char *tmp=getenv("TMPDIR");
 if(!tmp||tmp[0]!='/')tmp="/tmp";
 if(!realpath("/proc/self/exe",self))return 1;
 int fd=open("/proc/self/exe",O_RDONLY|O_CLOEXEC);
 if(fd<0)return 1;
 if(extract){
   strcpy(dir,"squashfs-root");
   if(mkdir(dir,0700)) {perror(dir);return 1;}
 }else if(snprintf(dir,sizeof dir,"%s/maono-XXXXXX",tmp)>=sizeof dir||!mkdtemp(dir)){perror("mkdtemp");return 1;}
 int root=open(dir,O_DIRECTORY|O_RDONLY|O_CLOEXEC);
 if(root<0)return 1;
 size_t count=sizeof files/sizeof files[0];
 int rc=1;
 for(size_t i=0;i<count;i++){
   const struct entry *e=&files[i];
   if(e->dir){if(mkdirat(root,e->name,0700))goto done;continue;}
   int out=openat(root,e->name,O_CREAT|O_EXCL|O_WRONLY,e->mode);
   if(out<0)goto done;
   for(int j=0;j<e->size;){
     int n=e->size-j;
     if(n>sizeof buf)n=sizeof buf;
     if(pread(fd,buf,n,e->offset+j)!=n||write(out,buf,n)!=n){close(out);goto done;}
     j+=n;
   }
   if(close(out))goto done;
 }
 if(extract)return 0;
 if(snprintf(app,sizeof app,"%s/AppRun",dir)>=sizeof app)goto done;
 pid_t pid=fork();
 if(!pid){
    setenv("APPIMAGE",self,1);setenv("APPDIR",dir,1);
    argv[0]=app;execv(app,argv);perror("AppRun");_exit(126);
 }
 if(pid>0){
    int status;
    while(waitpid(pid,&status,0)<0)if(errno!=EINTR)goto done;
    rc=WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status);
 }
done:
 for(size_t i=count;i-->0;)unlinkat(root,files[i].name,files[i].dir?AT_REMOVEDIR:0);
 close(root);rmdir(dir);return rc;
}
