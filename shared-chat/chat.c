#define _POSIX_C_SOURCE 200809L
#include "OpenDoor.h"
#include "chat.h"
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
static int active=0,running=0,stopping=0,in_chat=0,online=0,players=0,bbses=0,chatting=0;
static char bbs[65],secret[257],url[512],handle[33],caller_hash[65],game_id[49],session[33];
static int display_width=79;
static char lines[16][384];static int line_count=0;static unsigned generation=0;
typedef struct {char text[161],event[33];} Pending;
static Pending queue[8];static int queued=0;static long long cursor=0,sequence=0;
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
 DWORD status=0;return pn_request(endpoint,L"POST",body,signature,out,cap,&status)&&status>=200&&status<300;
#else
 char req[]="/tmp/anet-chat-in-XXXXXX",res[]="/tmp/anet-chat-out-XXXXXX",err[]="/tmp/anet-chat-error-XXXXXX",data[128],hdr[128];int fd,of,ef,st,ok=0;pid_t pid;posix_spawn_file_actions_t a;FILE*f;
 fd=mkstemp(req);of=mkstemp(res);ef=mkstemp(err);if(fd<0||of<0||ef<0)goto done;
 f=fdopen(fd,"wb");if(!f){close(fd);fd=-1;goto done;}fd=-1;if(fwrite(body,1,strlen(body),f)!=strlen(body)){fclose(f);goto done;}if(fclose(f))goto done;
 close(of);of=-1;snprintf(data,sizeof data,"@%s",req);snprintf(hdr,sizeof hdr,"X-A-Net-Signature: %s",signature?signature:"");
 {char *args[]={"curl","-q","--fail","--silent","--max-time","4","--connect-timeout","2","--max-filesize","32768","--proto","=https","--output",res,"--header","Content-Type: application/json","--header",hdr,"--data-binary",data,(char*)endpoint,NULL};
 posix_spawn_file_actions_init(&a);posix_spawn_file_actions_adddup2(&a,ef,STDERR_FILENO);posix_spawn_file_actions_adddup2(&a,ef,STDOUT_FILENO);
 st=posix_spawnp(&pid,"curl",&a,NULL,args,environ);posix_spawn_file_actions_destroy(&a);close(ef);ef=-1;if(st)goto done;
 do{st=0;}while(waitpid(pid,&st,0)<0&&errno==EINTR);if(!WIFEXITED(st)||WEXITSTATUS(st))goto done;}
 ok=read_file(res,out,cap);
 done:if(fd>=0)close(fd);if(of>=0)close(of);if(ef>=0)close(ef);unlink(req);unlink(res);unlink(err);return ok;
#endif
}
static void plain(const char*src,char*dst,size_t cap){size_t n=0;while(*src&&n+1<cap){unsigned char c=*src++;if(c=='|'&&isdigit((unsigned char)src[0])&&src[0]&&src[1]&&isdigit((unsigned char)src[1])){src+=2;continue;}if(c>=32&&c<127&&c!='`')dst[n++]=(char)c;}dst[n]=0;}
static void prompt(const char*text,char*out,size_t cap){char b[1024];printf("%s [%s]: ",text,out);fflush(stdout);if(fgets(b,sizeof b,stdin)){b[strcspn(b,"\r\n")]=0;if(*b&&strlen(b)<cap)strcpy(out,b);}}
/* Chat settings are separate from scores. Unknown existing JSON fields survive. */
static int save_settings(const char*original,int enabled,const char*identity,const char*key,const char*address){char eb[130],es[520],eu[1024],result[32768],backup[512],temp[512];CJ j;int i,n;size_t used=0;FILE*f;
 if(!cj_escape(identity,eb,sizeof eb)||!cj_escape(key,es,sizeof es)||!cj_escape(address,eu,sizeof eu))return 0;
 if(original&&*original&&!cj_parse(&j,original))return 0;
 used=(size_t)snprintf(result,sizeof result,"{\"enabled\":%s,\"bbs\":\"%s\",\"secret\":\"%s\",\"url\":\"%s\"",enabled?"true":"false",eb,es,eu);
 if(original&&*original){for(i=1;i<j.t[0].next;){char k[128];int value=i+1;if(!cj_text(&j,i,k,sizeof k))return 0;if(strcmp(k,"enabled")&&strcmp(k,"bbs")&&strcmp(k,"secret")&&strcmp(k,"url")){n=j.t[value].end-j.t[i].start;if(used+(size_t)n+3>=sizeof result)return 0;result[used++]=',';memcpy(result+used,original+j.t[i].start,(size_t)n);used+=(size_t)n;}i=j.t[value].next;}}
 strcpy(result+used,"}\n");
 if(original&&*original){for(i=1;i<10000;i++){snprintf(backup,sizeof backup,"chat.json.previous.%d",i);f=fopen(backup,"rb");if(f){fclose(f);continue;}break;}if(i==10000)return 0;
#ifdef _WIN32
 if(!CopyFileA("chat.json",backup,TRUE))return 0;
#else
 if(link("chat.json",backup))return 0;
#endif
 }
#ifdef _WIN32
 snprintf(temp,sizeof temp,"chat.json.tmp.%lu",(unsigned long)GetCurrentProcessId());f=fopen(temp,"wb");if(!f)return 0;
#else
 strcpy(temp,"chat.json.tmp.XXXXXX");i=mkstemp(temp);if(i<0)return 0;f=fdopen(i,"wb");if(!f){close(i);unlink(temp);return 0;}
#endif
 if(fwrite(result,1,strlen(result),f)!=strlen(result)||fflush(f)){fclose(f);remove(temp);return 0;}
#ifndef _WIN32
 if(fsync(fileno(f))){fclose(f);remove(temp);return 0;}
#endif
 if(fclose(f)){remove(temp);return 0;}
#ifdef _WIN32
 if(!MoveFileExA(temp,"chat.json",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){remove(temp);return 0;}
#else
 if(rename(temp,"chat.json")){remove(temp);return 0;}
#endif
 return 1;}
int anet_chat_config(const char*display,const char*game,int choice){char existing[16384]="",sync[16384],identity[65]="",key[257]="",address[512]="https://chat.a-net.online",answer[16]="N",source[512]="hub/sync.json",body[512],response[4096],eb[130];CJ j;int enabled=0;
 {FILE *check=fopen("chat.json","rb");if(check){fclose(check);if(!read_file("chat.json",existing,sizeof existing)){puts("Cannot read existing chat.json; preserved unchanged.");return 1;}}}
 if(existing[0]){if(!cj_parse(&j,existing)){puts("Invalid chat.json; preserved unchanged.");return 1;}enabled=cj_number(&j,"enabled");{char v[16];if(cj_get(&j,"enabled",v,sizeof v)&&!strcmp(v,"true"))enabled=1;}cj_get(&j,"bbs",identity,sizeof identity);cj_get(&j,"secret",key,sizeof key);cj_get(&j,"url",address,sizeof address);}
 if(!*identity){plain(display,identity,sizeof identity);}
 strcpy(answer,enabled?"Y":"N");
 if(choice<0){puts("\nA-Net shared lobby setup (independent of score sharing)");prompt("Enable shared live chat? Y/N",answer,sizeof answer);if(strcmp(answer,"Y")&&strcmp(answer,"y")&&strcmp(answer,"N")&&strcmp(answer,"n")){puts("Enter Y or N.");return 1;}enabled=answer[0]=='Y'||answer[0]=='y';}else enabled=choice;
 if(enabled){FILE*sf=fopen("scores.json","rb");if(sf){fclose(sf);strcpy(source,"scores.json");}if(strncmp(address,"https://",8)){puts("Chat requires HTTPS.");return 1;}
  if(!*key&&read_file(source,sync,sizeof sync)&&cj_parse(&j,sync)){cj_get(&j,"bbs",identity,sizeof identity);cj_get(&j,"secret",key,sizeof key);}
  if(!*key){prompt("Existing Hub credential file (or NONE for a new BBS)",source,sizeof source);if(strcmp(source,"NONE")&&strcmp(source,"none")&&read_file(source,sync,sizeof sync)&&cj_parse(&j,sync)){cj_get(&j,"bbs",identity,sizeof identity);cj_get(&j,"secret",key,sizeof key);}}
  if(!*key){prompt("BBS enrollment name",identity,sizeof identity);if(!cj_escape(identity,eb,sizeof eb)||!*identity){puts("Invalid BBS name.");return 1;}snprintf(body,sizeof body,"{\"bbs\":\"%s\",\"game\":\"%s\"}",eb,game);if(!request("https://scores.a-net.online/v1/enroll/auto",body,NULL,response,sizeof response)||!cj_parse(&j,response)||!cj_get(&j,"secret",key,sizeof key)||strlen(key)<32){puts("Enrollment failed. If this BBS is already registered, reuse its original Hub credential file; no settings changed.");return 1;}}
  if(strlen(key)<32||strlen(key)>256){puts("Invalid Hub credential; no settings changed.");return 1;}
 }
 if(!save_settings(existing,enabled,identity,key,address)){puts("Cannot safely save chat settings.");return 1;}
 memset(key,0,sizeof key);puts(enabled?"Shared live chat enabled. Existing scores and profiles preserved.":"Shared live chat disabled; hidden from the menu.");return 0;}
static void add_line(const char*s){char clean[384];size_t offset=0,length;{size_t n=0;while(*s&&n+1<sizeof clean){unsigned char c=*s++;if(c>=32&&c<127&&c!='`')clean[n++]=(char)c;}clean[n]=0;}length=strlen(clean);do{size_t take=length-offset;if(take>(size_t)display_width)take=(size_t)display_width;if(line_count==16){memmove(lines,lines+1,sizeof lines-sizeof lines[0]);line_count--;}memcpy(lines[line_count],clean+offset,take);lines[line_count++][take]=0;offset+=take;}while(offset<length);generation++;}
static int exchange(const char*op,int location,Pending*message){char eb[130],eh[80],text[330],body[2048],sig[65],endpoint[1024],reply[32768];CJ j;int array,i;
 if(!cj_escape(bbs,eb,sizeof eb)||!cj_escape(handle,eh,sizeof eh))return 0;
 snprintf(body,sizeof body,"{\"bbs\":\"%s\",\"game\":\"%s\",\"session\":\"%s\",\"op\":\"%s\",\"seq\":%lld,\"timestamp\":%lld,\"player\":\"%s\",\"caller\":\"%s\",\"location\":\"%s\",\"cursor\":%lld",eb,game_id,session,op,++sequence,(long long)time(NULL),eh,caller_hash,location?"chat":"playing",cursor);
 if(message){if(!cj_escape(message->text,text,sizeof text))return 0;{size_t n=strlen(body);snprintf(body+n,sizeof body-n,",\"event\":\"%s\",\"text\":\"%s\"",message->event,text);}}strcat(body,"}");
 hmac_hex(secret,body,strlen(body),sig);snprintf(endpoint,sizeof endpoint,"%s/v1/chat",url);
 if(!request(endpoint,body,sig,reply,sizeof reply)||!cj_parse(&j,reply))return 0;
 if(!strcmp(op,"leave"))return 1;
 LOCK();online=1;players=(int)cj_number(&j,"players");bbses=(int)cj_number(&j,"bbses");chatting=(int)cj_number(&j,"chatting");generation++;
 cursor=cj_number(&j,"cursor");array=cj_key(&j,0,"lines");if(array>=0&&j.t[array].type=='['){for(i=array+1;i<j.t[array].next;i=j.t[i].next){char line[384];if(cj_text(&j,i,line,sizeof line))add_line(line);}}
 UNLOCK();return 1;}
#ifdef _WIN32
static unsigned __stdcall worker(void*unused)
#else
static void *worker(void*unused)
#endif
{unsigned ticks=100;int previous=-1; (void)unused;
 for(;;){int stop,location,n;Pending message;LOCK();stop=stopping;location=in_chat;n=queued;if(n)message=queue[0];UNLOCK();if(stop)break;
  if(previous!=location||(n&&ticks>=20U)||ticks>=(location?20U:100U)){int ok=exchange(n?"message":"poll",location,n?&message:NULL);LOCK();if(ok&&n){memmove(queue,queue+1,(size_t)(queued-1)*sizeof queue[0]);queued--;}if(!ok){online=0;generation++;}UNLOCK();previous=location;ticks=0;}nap(100);ticks++;
 }exchange("leave",0,NULL);
#ifdef _WIN32
 return 0;
#else
 return NULL;
#endif
}
void anet_chat_start(const char*player,const char*caller,const char*game){char cfg[16384],v[16];CJ j;if(!read_file("chat.json",cfg,sizeof cfg)||!cj_parse(&j,cfg)||!cj_get(&j,"enabled",v,sizeof v)||(strcmp(v,"true")&&strcmp(v,"1")))return;
 if(!cj_get(&j,"bbs",bbs,sizeof bbs)||!cj_get(&j,"secret",secret,sizeof secret)||strlen(secret)<32||!cj_get(&j,"url",url,sizeof url)||strncmp(url,"https://",8)||!random_id(session))return;
 display_width=od_control.user_screenwidth>0?(int)od_control.user_screenwidth-1:79;if(display_width<40)display_width=79;if(display_width>100)display_width=100;
 plain(player,handle,sizeof handle);if(!*handle)strcpy(handle,"Player");sha_hex(caller?caller:player,strlen(caller?caller:player),caller_hash);snprintf(game_id,sizeof game_id,"%s",game);
#ifdef _WIN32
 InitializeCriticalSection(&guard);thread=(HANDLE)_beginthreadex(NULL,0,worker,NULL,0,NULL);if(!thread){DeleteCriticalSection(&guard);return;}
#else
 if(pthread_create(&thread,NULL,worker,NULL))return;
#endif
 active=running=1;}
int anet_chat_enabled(void){return active;}
int anet_chat_counts(int*p,int*b,int*c){int on;if(!active)return 0;LOCK();on=online;*p=players;*b=bbses;*c=chatting;UNLOCK();return on;}
void anet_chat_status(int row,int col,int width){char b[160];int on,p,bs,ch;if(!active)return;LOCK();on=online;p=players;bs=bbses;ch=chatting;UNLOCK();if(on)snprintf(b,sizeof b,"[C] SHARED CHAT | %d players / %d BBSes / %d in chat",p,bs,ch);else strcpy(b,"[C] SHARED CHAT | Hub unavailable - reconnecting");od_set_cursor(row,col);od_set_attrib(11);od_printf("%-*.*s",width,width,b);}
void anet_chat_room(void){char typed[161]="",snapshot[16][384],status[120];int count,n=0,w=od_control.user_screenwidth>0?(int)od_control.user_screenwidth-1:79,h=od_control.user_screen_length>0?(int)od_control.user_screen_length:24,rows,k,dirty=1;unsigned shown=~0U;if(!active)return;if(w>100)w=100;if(w<40)w=79;if(h>36)h=36;if(h<24)h=24;rows=h-7;if(rows>16)rows=16;
 LOCK();in_chat=1;UNLOCK();od_clr_scr();od_set_attrib(11);od_disp_str("A-NET SHARED GAME LOBBY");od_set_cursor(3,1);od_set_attrib(7);od_disp_str("Enter sends | /who shows counts | /quit or Esc returns to game");
 while(od_carrier()){unsigned gen;LOCK();gen=generation;count=line_count;if(gen!=shown){memcpy(snapshot,lines,sizeof lines);if(online)snprintf(status,sizeof status,"%d players online | %d BBSes | %d in chat",players,bbses,chatting);else strcpy(status,"Hub unavailable - reconnecting. Messages wait for delivery.");}UNLOCK();
  if(gen!=shown){int i,start=count>rows?count-rows:0;od_set_cursor(2,1);od_set_attrib(14);od_printf("%-*.*s",w,w,status);od_set_attrib(7);for(i=0;i<rows;i++){od_set_cursor(5+i,1);od_printf("%-*.*s",w,w,start+i<count?snapshot[start+i]:"");}shown=gen;dirty=1;}
  if(dirty){od_set_cursor(h-2,1);od_set_attrib(11);od_printf("> %-*.*s",w-2,w-2,n>w-2?typed+n-(w-2):typed);od_set_cursor(h-2,3+(n>w-2?w-2:n));dirty=0;}
  {tODInputEvent e;if(!od_get_input(&e,100,GETIN_NORMAL))continue;if(e.EventType!=EVENT_CHARACTER)continue;k=(unsigned char)e.chKeyPress;}
  if(k==27)break;
  if(k==13||k==10){if(!strcmp(typed,"/quit"))break;if(!strcmp(typed,"/who")){shown=~0U;}else if(n){Pending m;snprintf(m.text,sizeof m.text,"%s",typed);if(random_id(m.event)){LOCK();if(queued<8)queue[queued++]=m;else add_line("Message queue full; wait for delivery and try again.");UNLOCK();}}n=0;typed[0]=0;dirty=1;}
  else if((k==8||k==127)&&n){if(n<=w-2)od_disp_str("\b \b");else dirty=1;typed[--n]=0;}else if(k>=32&&k<127&&k!='`'&&n<160){char echo[2]={(char)k,0};typed[n++]=(char)k;typed[n]=0;if(n<=w-2)od_disp_str(echo);else dirty=1;}
 }
 LOCK();in_chat=0;UNLOCK();}
void anet_chat_stop(void){if(!running)return;LOCK();stopping=1;UNLOCK();
#ifdef _WIN32
 /* Worker owns its state until process exits. Do not delete a live lock. */
 if(WaitForSingleObject(thread,100)==WAIT_OBJECT_0){CloseHandle(thread);DeleteCriticalSection(&guard);}
#else
 pthread_detach(thread);
#endif
 running=active=0;}
