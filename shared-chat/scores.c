#define _POSIX_C_SOURCE 200809L
#include "OpenDoor.h"
#include "scores.h"
#include "chat_json.h"
#include "sha256.h"
#include <time.h>
#include <errno.h>
#ifdef _WIN32
#include "native_net.h"
#include <process.h>
static CRITICAL_SECTION guard;
static HANDLE thread;
#define LOCK() EnterCriticalSection(&guard)
#define UNLOCK() LeaveCriticalSection(&guard)
static void nap(unsigned ms){Sleep(ms);}
#else
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
extern char **environ;
static pthread_mutex_t guard=PTHREAD_MUTEX_INITIALIZER;
static pthread_t thread;
#define LOCK() pthread_mutex_lock(&guard)
#define UNLOCK() pthread_mutex_unlock(&guard)
static void nap(unsigned ms){struct timespec t={(time_t)(ms/1000),(long)(ms%1000)*1000000};nanosleep(&t,NULL);}
#endif

#ifndef _WIN32
#include <dirent.h>
#endif
static int read_file(const char*p,char*out,size_t cap){FILE*f=fopen(p,"rb");size_t n;if(!f)return 0;n=fread(out,1,cap-1,f);if(ferror(f)||!feof(f)){fclose(f);return 0;}out[n]=0;fclose(f);return 1;}
static int random_id(char out[33]){unsigned char b[16];int i;
#ifdef _WIN32
 HCRYPTPROV p=0;if(!CryptAcquireContextA(&p,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT))return 0;if(!CryptGenRandom(p,16,b)){CryptReleaseContext(p,0);return 0;}CryptReleaseContext(p,0);
#else
 int fd=open("/dev/urandom",O_RDONLY);ssize_t n;if(fd<0)return 0;n=read(fd,b,16);close(fd);if(n!=16)return 0;
#endif
 for(i=0;i<16;i++){sprintf(out+i*2,"%02x",b[i]);}
 out[32]=0;return 1;}
static int request(const char*endpoint,const char*body,const char*signature,char*out,size_t cap){
#ifdef _WIN32
 DWORD status=0;return pn_request(endpoint,body?L"POST":L"GET",body,signature,out,cap,&status)&&status>=200&&status<300;
#else
 char req[]="/tmp/anet-chat-in-XXXXXX",res[]="/tmp/anet-chat-out-XXXXXX",err[]="/tmp/anet-chat-error-XXXXXX",data[128],hdr[128];int fd,of,ef,st,ok=0;pid_t pid;posix_spawn_file_actions_t a;FILE*f;
 fd=mkstemp(req);of=mkstemp(res);ef=mkstemp(err);if(fd<0||of<0||ef<0)goto done;
 f=fdopen(fd,"wb");if(!f){close(fd);fd=-1;goto done;}fd=-1;if(body&&fwrite(body,1,strlen(body),f)!=strlen(body)){fclose(f);goto done;}if(fclose(f))goto done;
 close(of);of=-1;snprintf(data,sizeof data,"@%s",req);snprintf(hdr,sizeof hdr,"X-A-Net-Signature: %s",signature?signature:"");
 {char *args[]={"curl","-q","--fail","--silent","--max-time","4","--connect-timeout","2","--max-filesize","32768","--proto","=https","--output",res,"--header","Content-Type: application/json","--header",hdr,"--request",body?"POST":"GET",body?"--data-binary":(char*)endpoint,body?data:NULL,body?(char*)endpoint:NULL,NULL};
 posix_spawn_file_actions_init(&a);posix_spawn_file_actions_adddup2(&a,ef,STDERR_FILENO);posix_spawn_file_actions_adddup2(&a,ef,STDOUT_FILENO);
 st=posix_spawnp(&pid,"curl",&a,NULL,args,environ);posix_spawn_file_actions_destroy(&a);close(ef);ef=-1;if(st)goto done;
 do{st=0;}while(waitpid(pid,&st,0)<0&&errno==EINTR);if(!WIFEXITED(st)||WEXITSTATUS(st))goto done;}
 ok=read_file(res,out,cap);
 done:if(fd>=0)close(fd);if(of>=0)close(of);if(ef>=0)close(ef);unlink(req);unlink(res);unlink(err);return ok;
#endif
}
static void plain(const char*src,char*dst,size_t cap){size_t n=0;while(*src&&n+1<cap){unsigned char c=*src++;if(c=='|'&&isdigit((unsigned char)src[0])&&src[0]&&src[1]&&isdigit((unsigned char)src[1])){src+=2;continue;}if(c>=32&&c<127&&c!='`')dst[n++]=(char)c;}dst[n]=0;}
static void prompt(const char*text,char*out,size_t cap){char b[1024];printf("%s [%s]: ",text,out);fflush(stdout);if(fgets(b,sizeof b,stdin)){b[strcspn(b,"\r\n")]=0;if(*b&&strlen(b)<cap)strcpy(out,b);}}
static int save_settings(const char*original,int enabled,const char*identity,const char*key,const char*address){char eb[130],es[520],eu[1024],result[32768],backup[512],temp[512];CJ j;int i,n;size_t used=0;FILE*f;
 if(!cj_escape(identity,eb,sizeof eb)||!cj_escape(key,es,sizeof es)||!cj_escape(address,eu,sizeof eu))return 0;
 if(original&&*original&&!cj_parse(&j,original))return 0;
 used=(size_t)snprintf(result,sizeof result,"{\"enabled\":%s,\"bbs\":\"%s\",\"secret\":\"%s\",\"url\":\"%s\"",enabled?"true":"false",eb,es,eu);
 if(original&&*original){for(i=1;i<j.t[0].next;){char k[128];int value=i+1;if(!cj_text(&j,i,k,sizeof k))return 0;if(strcmp(k,"enabled")&&strcmp(k,"bbs")&&strcmp(k,"secret")&&strcmp(k,"url")){n=j.t[value].end-j.t[i].start;if(used+(size_t)n+3>=sizeof result)return 0;result[used++]=',';memcpy(result+used,original+j.t[i].start,(size_t)n);used+=(size_t)n;}i=j.t[value].next;}}
 strcpy(result+used,"}\n");
 if(original&&*original){for(i=1;i<10000;i++){snprintf(backup,sizeof backup,"scores.json.previous.%d",i);f=fopen(backup,"rb");if(f){fclose(f);continue;}break;}if(i==10000)return 0;
#ifdef _WIN32
 if(!CopyFileA("scores.json",backup,TRUE))return 0;
#else
 if(link("scores.json",backup))return 0;
#endif
 }
#ifdef _WIN32
 snprintf(temp,sizeof temp,"scores.json.tmp.%lu",(unsigned long)GetCurrentProcessId());f=fopen(temp,"wb");if(!f)return 0;
#else
 strcpy(temp,"scores.json.tmp.XXXXXX");i=mkstemp(temp);if(i<0)return 0;f=fdopen(i,"wb");if(!f){close(i);unlink(temp);return 0;}
#endif
 #ifndef _WIN32
 {struct stat info;const char*source=original&&*original?"scores.json":"chat.json";if(!stat(source,&info)){if(fchmod(fileno(f),info.st_mode&0777)||((info.st_uid!=geteuid()||info.st_gid!=getegid())&&fchown(fileno(f),info.st_uid,info.st_gid))){fclose(f);remove(temp);return 0;}}}
#endif
 if(fwrite(result,1,strlen(result),f)!=strlen(result)||fflush(f)){fclose(f);remove(temp);return 0;}
#ifndef _WIN32
 if(fsync(fileno(f))){fclose(f);remove(temp);return 0;}
#endif
 if(fclose(f)){remove(temp);return 0;}
#ifdef _WIN32
 if(!MoveFileExA(temp,"scores.json",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){remove(temp);return 0;}
#else
 if(rename(temp,"scores.json")){remove(temp);return 0;}
#endif
 return 1;}
static const char *ids[6]={"anetarcade-frogger","anetarcade-galaga","anetarcade-pong","anetarcade-turtle","anetarcade-manhole","anetarcade-dotmuncher"};   /* the names from 1.x: the old scores are under them */
static char identity[65],credential[257],address[512];static int enabled=0,started=0,stop=0;
/* boards 0-5: best ever; 6-11: today's challenge, the hub's board for one UTC day */
#define BOARDS 12
static char cache[BOARDS][32768];static int connected[BOARDS]={0};
static long today(void){time_t t=time(NULL);struct tm*tm=gmtime(&t);return tm?(tm->tm_year+1900)*10000L+(tm->tm_mon+1)*100L+tm->tm_mday:0;}
static int load_settings(void){char text[16384],flag[16];CJ j;enabled=0;
 if(!read_file("scores.json",text,sizeof text)||!cj_parse(&j,text))return 0;
 if(!cj_get(&j,"enabled",flag,sizeof flag)||strcmp(flag,"true"))return 0;
 if(!cj_get(&j,"bbs",identity,sizeof identity)||!cj_get(&j,"secret",credential,sizeof credential)||!cj_get(&j,"url",address,sizeof address)||strlen(credential)<32||strncmp(address,"https://",8))return 0;
 enabled=1;return 1;}
int anet_scores_enabled(void){return enabled;}
int anet_scores_config(const char*display){char original[16384]="",source[16384],bbs[65],key[257]="",url[512]="https://scores.a-net.online",answer[16]="N",body[512],reply[4096],eb[130];CJ j;
 plain(display,bbs,sizeof bbs);
 {FILE*f=fopen("scores.json","rb");if(f){fclose(f);if(!read_file("scores.json",original,sizeof original)||!cj_parse(&j,original)){puts("Cannot read scores.json; no changes made.");return 1;}cj_get(&j,"bbs",bbs,sizeof bbs);cj_get(&j,"secret",key,sizeof key);cj_get(&j,"url",url,sizeof url);{char flag[16];if(cj_get(&j,"enabled",flag,sizeof flag)&&!strcmp(flag,"true"))strcpy(answer,"Y");}}}
 puts("\nInterBBS scores setup - a leaderboard for each game");prompt("Enable InterBBS score sharing? Y/N",answer,sizeof answer);
 if(strcmp(answer,"Y")&&strcmp(answer,"y")&&strcmp(answer,"N")&&strcmp(answer,"n")){puts("Enter Y or N.");return 1;}
 if(answer[0]=='Y'||answer[0]=='y'){
  if(strncmp(url,"https://",8)){puts("Score hub requires HTTPS.");return 1;}
  if(!*key){const char *paths[]={"chat.json","hub/sync.json"};int i;for(i=0;i<2;i++)if(read_file(paths[i],source,sizeof source)&&cj_parse(&j,source)&&cj_get(&j,"secret",key,sizeof key)&&strlen(key)>=32){cj_get(&j,"bbs",bbs,sizeof bbs);break;}if(strlen(key)<32)*key=0;}
  if(!*key){char path[512]="NONE";prompt("Existing hub credential file (NONE for new enrollment)",path,sizeof path);if(strcmp(path,"NONE")&&strcmp(path,"none")){if(!read_file(path,source,sizeof source)||!cj_parse(&j,source)||!cj_get(&j,"secret",key,sizeof key)||!cj_get(&j,"bbs",bbs,sizeof bbs)){puts("Cannot load credentials; no settings changed.");return 1;}}}
  if(!*key){prompt("BBS enrollment name",bbs,sizeof bbs);if(!cj_escape(bbs,eb,sizeof eb)||!*bbs)return 1;snprintf(body,sizeof body,"{\"bbs\":\"%s\",\"game\":\"anetarcade-frogger\"}",eb);if(!request("https://scores.a-net.online/v1/enroll/auto",body,NULL,reply,sizeof reply)||!cj_parse(&j,reply)||!cj_get(&j,"secret",key,sizeof key)){puts("Enrollment failed. Restore existing credentials for an already registered BBS.");return 1;}}
  if(strlen(key)<32)return 1;
 }
 if(!save_settings(original,answer[0]=='Y'||answer[0]=='y',bbs,key,url)){puts("Could not save scores.json.");return 1;}
 memset(key,0,sizeof key);puts("Score sharing settings saved; existing profiles and scores retained.");return 0;}
/* the nth score waiting to be sent: one the hub refuses must not hold up the rest */
static int queue_file(char *out,size_t cap,int nth){
#ifdef _WIN32
 WIN32_FIND_DATAA item;HANDLE find=FindFirstFileA("data\\interbbs-queue\\*.json",&item);if(find==INVALID_HANDLE_VALUE)return 0;while(nth>0&&FindNextFileA(find,&item))nth--;FindClose(find);if(nth)return 0;snprintf(out,cap,"data/interbbs-queue/%s",item.cFileName);return 1;
#else
 DIR*d=opendir("data/interbbs-queue");struct dirent*e;if(!d)return 0;while((e=readdir(d))){if(strlen(e->d_name)==37&&!strcmp(e->d_name+32,".json")&&nth--==0){snprintf(out,cap,"data/interbbs-queue/%s",e->d_name);closedir(d);return 1;}}closedir(d);return 0;
#endif
}
static int upload_one(int nth){char path[512],text[4096],game[49],player[80],event[33],mode[16]="story",eb[130],ep[170],body[4096],url[1024],signature[65],reply[4096];CJ j;long long score;
 if(!queue_file(path,sizeof path,nth))return -1;
 if(!read_file(path,text,sizeof text)||!cj_parse(&j,text)||!cj_get(&j,"game",game,sizeof game)||!cj_get(&j,"player",player,sizeof player)||!cj_get(&j,"event_id",event,sizeof event))return 0;
 if(cj_get(&j,"mode",mode,sizeof mode)&&!strcmp(mode,"daily")){if((long)cj_number(&j,"day")!=today()){remove(path);return 1;}}else strcpy(mode,"story");   /* the hub files a daily under the day it arrives: yesterday's is too late */
 score=cj_number(&j,"score");if(!cj_escape(identity,eb,sizeof eb)||!cj_escape(player,ep,sizeof ep))return 0;
 snprintf(body,sizeof body,"{\"game\":\"%s\",\"bbs\":\"%s\",\"player\":\"%s\",\"mode\":\"%s\",\"score\":%lld,\"timestamp\":%lld,\"event_id\":\"%s\"}",game,eb,ep,mode,score,(long long)time(NULL),event);
 hmac_hex(credential,body,strlen(body),signature);snprintf(url,sizeof url,"%s/v1/score",address);
 if(request(url,body,signature,reply,sizeof reply)&&cj_parse(&j,reply)){char ok[16];if(cj_get(&j,"ok",ok,sizeof ok)&&!strcmp(ok,"true")){remove(path);return 1;}}
 return 0;}
/* a hub without boards for each day sends its best-ever one, without "day": that's not today's */
static int is_day(CJ*j,long day){char d[16];return cj_text(j,cj_key(j,0,"day"),d,sizeof d)&&atol(d)==day;}
static void fetch_board(int game){char url[1024],reply[32768],path[120];CJ j;long day=game>=6?today():0;
 if(day)snprintf(url,sizeof url,"%s/v1/leaderboard?game=%s&mode=daily&day=%08ld",address,ids[game-6],day);else snprintf(url,sizeof url,"%s/v1/leaderboard?game=%s&mode=story",address,ids[game]);
 if(request(url,NULL,NULL,reply,sizeof reply)&&cj_parse(&j,reply)&&cj_key(&j,0,"scores")>=0&&(!day||is_day(&j,day))){
  LOCK();strcpy(cache[game],reply);connected[game]=1;UNLOCK();
  snprintf(path,sizeof path,"data/interbbs-%d.json",game);{char tmp[160],rid[33];FILE*f;if(!random_id(rid))return;snprintf(tmp,sizeof tmp,"%s.%s.tmp",path,rid);f=fopen(tmp,"wb");if(f){fwrite(reply,1,strlen(reply),f);fclose(f);
#ifdef _WIN32
   MoveFileExA(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
#else
   rename(tmp,path);
#endif
  }}
 }else{LOCK();connected[game]=0;UNLOCK();}}
#ifdef _WIN32
static unsigned __stdcall worker(void*unused){
#else
static void*worker(void*unused){
#endif
 int board=0,tick=0,nth=0,sent=0;(void)unused;for(;;){int quitting;LOCK();quitting=stop;UNLOCK();if(quitting)break;if(tick%10==0||sent==1){sent=upload_one(nth);if(sent==0)nth++;else if(sent<0)nth=0;}if(tick%12==0||(board<BOARDS&&tick%2==0))fetch_board(board++%BOARDS);nap(1000);tick++;}return 0;}
void anet_scores_start(void){int i;if(!load_settings())return;
#ifdef _WIN32
 InitializeCriticalSection(&guard);CreateDirectoryA("data",NULL);CreateDirectoryA("data/interbbs-queue",NULL);
#else
 mkdir("data",0755);mkdir("data/interbbs-queue",0755);
#endif
 for(i=0;i<BOARDS;i++){char path[120];snprintf(path,sizeof path,"data/interbbs-%d.json",i);read_file(path,cache[i],sizeof cache[i]);}
 stop=0;
#ifdef _WIN32
 thread=(HANDLE)_beginthreadex(NULL,0,worker,NULL,0,NULL);started=thread!=NULL;
#else
 started=pthread_create(&thread,NULL,worker,NULL)==0;
#endif
}
void anet_scores_stop(void){if(!started)return;LOCK();stop=1;UNLOCK();
#ifdef _WIN32
 WaitForSingleObject(thread,INFINITE);CloseHandle(thread);DeleteCriticalSection(&guard);
#else
 pthread_join(thread,NULL);
#endif
 started=0;}
void anet_scores_record(int game,const char*handle,long score,long day){char id[33],extra[48]="",name[80],escaped[170],path[512],temp[512];FILE*f;if(!enabled||game<0||game>=6||score<0||score>100000000||!random_id(id))return;plain(handle,name,sizeof name);if(!*name||!cj_escape(name,escaped,sizeof escaped))return;snprintf(path,sizeof path,"data/interbbs-queue/%s.json",id);snprintf(temp,sizeof temp,"data/interbbs-queue/%s.tmp",id);if(day)snprintf(extra,sizeof extra,",\"mode\":\"daily\",\"day\":%ld",day);f=fopen(temp,"wb");if(!f)return;fprintf(f,"{\"game\":\"%s\",\"player\":\"%s\",\"score\":%ld,\"event_id\":\"%s\"%s}",ids[game],escaped,score,id,extra);if(fflush(f)){fclose(f);remove(temp);return;}
#ifndef _WIN32
 if(fsync(fileno(f))){fclose(f);remove(temp);return;}
#endif
 if(fclose(f)){remove(temp);return;}
#ifdef _WIN32
 MoveFileExA(temp,path,MOVEFILE_WRITE_THROUGH);
#else
 rename(temp,path);
#endif
}
int anet_scores_board(int game,int daily,AnetScore*row,int max,int*online){static char text[32768];static CJ j;int array,i,n=0;*online=0;if(!enabled||game<0||game>=6)return 0;if(daily)game+=6;
 LOCK();strcpy(text,cache[game]);*online=connected[game];UNLOCK();
 if(!*text||!cj_parse(&j,text)||(daily&&!is_day(&j,today()))||(array=cj_key(&j,0,"scores"))<0)return 0;
 for(i=array+1;i<j.t[array].next&&n<max;i=j.t[i].next){char player[80],bbs[80],score[40];if(!cj_text(&j,cj_key(&j,i,"player"),player,sizeof player)||!cj_text(&j,cj_key(&j,i,"bbs"),bbs,sizeof bbs)||!cj_text(&j,cj_key(&j,i,"score"),score,sizeof score))continue;
  plain(player,row[n].player,sizeof row[n].player);plain(bbs,row[n].bbs,sizeof row[n].bbs);row[n++].score=atol(score);}
 return n;}
