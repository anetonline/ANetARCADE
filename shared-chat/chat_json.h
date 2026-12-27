#ifndef ANET_CHAT_JSON_H
#define ANET_CHAT_JSON_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
typedef struct {int start,end,next,type;} CJToken;
typedef struct {const char *s;int pos,n;CJToken t[512];} CJ;
static void cj_space(CJ*j){while(isspace((unsigned char)j->s[j->pos]))j->pos++;}
static int cj_value(CJ*j,int depth){int i,end;if(depth>16||j->n>=512)return -1;cj_space(j);i=j->n++;j->t[i].start=j->pos;j->t[i].type=j->s[j->pos];
 if(j->s[j->pos]=='"'){j->pos++;while(j->s[j->pos]&&j->s[j->pos]!='"'){unsigned char c=j->s[j->pos++];if(c<32)return -1;if(c=='\\'){c=j->s[j->pos++];if(!c||!strchr("\"\\/bfnrtu",c))return -1;if(c=='u'){int k;for(k=0;k<4;k++)if(!isxdigit((unsigned char)j->s[j->pos++]))return -1;}}}if(j->s[j->pos++]!='"')return -1;
 }else if(j->s[j->pos]=='{'||j->s[j->pos]=='['){int object=j->s[j->pos++]=='{';end=object?'}':']';cj_space(j);if(j->s[j->pos]!=end){for(;;){if(object){cj_space(j);if(j->s[j->pos]!='"'||cj_value(j,depth+1)<0)return -1;cj_space(j);if(j->s[j->pos++]!=':')return -1;}if(cj_value(j,depth+1)<0)return -1;cj_space(j);if(j->s[j->pos]!=',')break;j->pos++;}}if(j->s[j->pos++]!=end)return -1;
 }else {int start=j->pos;while(j->s[j->pos]&&!strchr(",]} \r\n\t",j->s[j->pos]))j->pos++;if(j->pos==start)return -1;{char b[80];int n=j->pos-start;if(n>=80)return -1;memcpy(b,j->s+start,n);b[n]=0;if(strcmp(b,"true")&&strcmp(b,"false")&&strcmp(b,"null")){char *p=b;if(*p=='-')p++;if(*p=='0'){p++;if(isdigit((unsigned char)*p))return -1;}else{if(*p<'1'||*p>'9')return -1;while(isdigit((unsigned char)*p))p++;}if(*p=='.'){p++;if(!isdigit((unsigned char)*p))return -1;while(isdigit((unsigned char)*p))p++;}if(*p=='e'||*p=='E'){p++;if(*p=='+'||*p=='-')p++;if(!isdigit((unsigned char)*p))return -1;while(isdigit((unsigned char)*p))p++;}if(*p)return -1;}}}
 j->t[i].end=j->pos;j->t[i].next=j->n;return i;}
static int cj_parse(CJ*j,const char*s){memset(j,0,sizeof(*j));j->s=s;if(cj_value(j,0)<0)return 0;cj_space(j);return !s[j->pos]&&j->t[0].type=='{';}
static int cj_text(CJ*j,int i,char*out,size_t cap){int p,end;size_t n=0;if(i<0||i>=j->n||cap<1)return 0;p=j->t[i].start;end=j->t[i].end;if(j->t[i].type=='"'){p++;end--;}
 while(p<end){unsigned char c=j->s[p++];if(c=='\\'&&j->t[i].type=='"'){c=j->s[p++];if(c=='u'){char h[5];unsigned long v;memcpy(h,j->s+p,4);h[4]=0;p+=4;v=strtoul(h,NULL,16);if(v>127||v==0)return 0;c=(unsigned char)v;}else if(c=='n')c='\n';else if(c=='r')c='\r';else if(c=='t')c='\t';else if(c=='b')c='\b';else if(c=='f')c='\f';}if(n+1>=cap)return 0;out[n++]=(char)c;}out[n]=0;return 1;}
static int cj_key(CJ*j,int object,const char*key){int i;char k[128];if(object<0||j->t[object].type!='{')return -1;for(i=object+1;i<j->t[object].next;){int value=i+1;if(!cj_text(j,i,k,sizeof k))return -1;if(!strcmp(k,key))return value;i=j->t[value].next;}return -1;}
static int cj_get(CJ*j,const char*key,char*out,size_t cap){return cj_text(j,cj_key(j,0,key),out,cap);}
static long long cj_number(CJ*j,const char*k){char b[80];return cj_get(j,k,b,sizeof b)?strtoll(b,NULL,10):0;}
static int cj_escape(const char*s,char*out,size_t cap){size_t n=0;while(*s){unsigned char c=*s++;if(c<32||c>=127||c=='`')return 0;if(c=='"'||c=='\\'){if(n+2>=cap)return 0;out[n++]='\\';}if(n+1>=cap)return 0;out[n++]=(char)c;}out[n]=0;return 1;}
#endif
