/***************************************************************************
 *                                                                         *
 *   TCPIRC.C                                                              *
 *                                                                         *
 *   IRC Client for Vircom's MajorTCP/IP (Major BBS 6.2 and Worldgroup,    *
 *   DOS), beta 10 of October 1996.  Computerized Horizons.                *
 *                                                                         *
 *   Reconstructed from TCPIRC.DLL.  Names of routines, variables and      *
 *   members, and the line each statement is on (hence the blank lines     *
 *   and some long ones), are those of the DLL's debug information.        *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "tcplib.h"
#include "ftf.h"
#include "ftg.h"
#include "fup.h"
#include "tcpirc.h"
#include "ircmsg.h"
#include "license.h"

void EXPORT init__tcpirc(void);
void EXPORT startlist(void);
void listgotdns(int ret,int sockfd,int hint);
void list_ntfy(int sockfd,word what);
void processlist(char *where);
void listrefresh(void);
int EXPORT ircinp(void);
void EXPORT irc_del(char *userid);
void gotdns(int ret,int sockfd,int hint);
void chaninfo(void);
int findctcp(void);
void cyclerou(void);
void dcc_ntfy(int sockfd,word what);
void dccul_ntfy(int sockfd,word what);
void dcculsendsome(int sockfd);
void closedccul(int sockfd);
void my_ntfy(int sockfd,word what);
void EXPORT printmsg(char *where);
void kickuser(char *where);
void doctcp(void);
void procfromserver(char *samewhere);
void proclist(void);
int dcchdnl(int tshcod);
int dccupload(int fupcod);
void EXPORT parse(char *startptr,int recaction);
void getnickname(char *startptr);
void newnickname(char *where);
void nextserver(void);
void nextdefault(void);
void clearips(void);
void deduct(void);
void lostcarr(void);
void irc_shutdown(void);
void check_dualdefault(char *srvnam,char *rcvd);
void start_surcharge(int unum,struct userinfo *irc);
void end_surcharge(int unum,struct userinfo *irc);
int check_surcharge(int unum);
void do_surcharge(int unum,struct userinfo *irc);
void kick_out(int unum);
char *srv_parse(int what,char *name);
void pong(int sock,char *stg);
void init_join(struct userinfo *iu);

struct module tcpirc={             /* module interface block              */
     "",                           /*    name used to refer to this module */
     NULL,                         /*    user logon supplemental routine  */
     ircinp,                       /*    input routine if selected        */
     cyclerou,                     /*    status-input routine if selected */
     NULL,                         /*    "injoth" routine for this module */
     NULL,                         /*    user logoff supplemental routine */
     lostcarr,                     /*    hangup (lost carrier) routine    */
     NULL,                         /*    midnight cleanup routine         */
     irc_del,                      /*    delete-account routine           */
     irc_shutdown,                 /*    finish-up (sys shutdown) routine */
};

struct tcpsrv *dccchatsrv=NULL;    /* server for DCC chats (not used)     */
struct userinfo *tempptr;          /* session of some channel             */
char *tmpptr;                      /* general-purpose text pointer        */
struct user *othptr;               /* user structure of some channel      */
struct savedata savedata;          /* record of TCPIRC.DAT                */
int ircstate;                      /* IRC client module state number      */
int i,j,k;                         /* general-purpose integers            */
int debug;                         /* CNF option: audit trail for the list */
int debug2;                        /* CNF option: show raw server output  */
char domainname[HSTSIZ],userid[HSTSIZ]; /* host name of this system */
char fromwhom[NIKSIZ];             /* nickname a line comes from          */
unsigned defprt;                   /* default IRC port                    */
int defmin;                        /* CNF option DEFMIN                   */
int ircinpl;                       /* CNF option IRCINPL                  */
int carabt;                        /* CNF option: does ^ erase the line?  */
unsigned numservers;               /* number of entries in servers[]      */
int cd;                            /* server the channel list comes from  */
struct Servers_Defs servers[NSERVERS]; /* servers in the CNF options */
char defnam[NIKSIZ];               /* random nickname for fetching a list */
char whocolor[2][TXTSIZ];          /* mark of [0] users, [1] operators    */
char nput[256];                    /* line for the server                 */
char sendbuff[BUFSIZE];            /* work area for lines to the server   */
char tempbuff[BUFSIZE];            /* parse(): copy of the line           */
char *textstart;                   /* command in a line of the server     */
int numwords;                      /* number of parameters                */
char *words[MAXPRM];               /* the parameters                      */
FILE *ircmsg;                      /* message file handle                 */
char *ircnkey;                     /* CNF option IRCNKEY                  */
char *dcckey;                      /* CNF option DCCKEY                   */
char *chtkey;                      /* CNF option CHTKEY                   */
char *adtkey;                      /* CNF option ADTKEY                   */
char *defchn;                      /* CNF option DEFCHN                   */
char *joinky;                      /* CNF option JOINKY                   */
char *surkey;                      /* CNF option SURKEY                   */
char *nsurkey;                     /* CNF option NSURKEY                  */
char *quotekey;                    /* CNF option QUOTEKEY                 */
int ircrate;                       /* CNF option IRCRATE                  */
int motddsp;                       /* CNF option MOTDDSP                  */
char *badwords[NADTWD];            /* CNF options: "adult" words          */
int numbadwords;                   /* ...number of them in use            */
char letteron;                     /* (not used)                          */
struct list *listptr;              /* channel list: names                 */
struct list2 *list2ptr;            /* ...number of users, "adult" flag    */
struct desc *descptr;              /* ...topics                           */
struct points *pointsptr;          /* ...index in order of names          */
int nlist;                         /* list in use: channels with topics   */
int ndlist;                        /* ...end of those without a topic     */
int totpoints;                     /* ...all channels                     */
int highlist;                      /* ...channels the server has          */
int tempnlist;                     /* list being fetched: the same        */
int tempndlist;
int temptotpoints;
int temphighlist;
int lastchunk;                     /* refreshing: next channel            */
int prelastchunk;                  /* ...first channel of the last request */
char isondefault[MAXTRM];          /* per channel, user on default server? */
int lastused;                      /* ...user whose connection is used    */
int listsocket;                    /* socket for fetching the list        */
struct sockaddr listinfo;          /* ...address of the server            */
int flags;                         /* flags of the channel list           */
int prfit;                         /* is this line of the server not known */
int lstmin;                        /* CNF option LSTMIN                   */
int lsfreq;                        /* CNF option LSFREQ                   */
int fchunk;                        /* CNF option FCHUNK                   */
int dccfre;                        /* CNF option DCCFRE                   */
int dccmax;                        /* CNF option DCCMAX                   */
int dnsclr;                        /* CNF option DNSCLR                   */
int onedef;                        /* CNF option ONEDEF (not used)        */
int binsortptr;                    /* binary search: middle               */
int lowestposs;                    /* ...lower end                        */
int highestposs;                   /* ...upper end                        */
unsigned long freespace;           /* free disk space                     */
int dnshint;                       /* hint for dnslookup()                */
int openhint;                      /* (not used)                          */
long secstart;                     /* (not used)                          */
long secstart2;                    /* (not used)                          */
int connecttries;                  /* attempts at fetching a list         */
int quikfreq;                      /* seconds until the next attempt      */
int totlst;                        /* CNF option TOTLST                   */
int dscmax;                        /* CNF option DSCMAX                   */
static BTVFILE *ircbtv;            /* TCPIRC.DAT                          */
char *tempdccptr;                  /* bytes of a DCC byte count           */
unsigned long tempdcclong;         /* DCC upload: bytes acknowledged      */









































































































































































































































































































/* initialize the IRC client */
void EXPORT
init__tcpirc(void)
{
     ircmsg=opnmsg("TCPIRC.MCV");

     debug=ynopt(IRCDEB);
     debug2=ynopt(IRCDB2);

     mkdir("TCPIRC");

     stzcpy(tcpirc.descrp,gmdnam("TCPIRC.MDF"),MNMSIZ);
     ircstate=register_module(&tcpirc);

     ircbtv=opnbtv("TCPIRC.DAT",BTVSIZ);

     defprt=DEFPORT;
     ircinpl=numopt(IRCINPL,10,255);
     carabt=ynopt(CARABT);
     totlst=numopt(TOTLST,1,4350);
     dscmax=numopt(DSCMAX,1,1150);
     if (dscmax > totlst) {
          shocst("TCPIRC Configuration Error","CNF Option DSCMAX should not be greater than TOTLST");
          dscmax=totlst;
     }

     motddsp=ynopt(MOTDDSP);

     defmin=numopt(DEFMIN,1,1000);
     lstmin=numopt(LSTMIN,1,1000);
     lsfreq=numopt(LSFREQ,30,7200);
     onedef=ynopt(ONEDEF);
     dnsclr=numopt(DNSCLR,0,30000);
     if (dnsclr > 9) {
          rtkick(dnsclr,clearips);
     }
     fchunk=numopt(FCHUNK,1,60);
     dccfre=numopt(DCCFRE,0,10000);
     dccmax=numopt(DCCMAX,0,30000);


     ircnkey=stgopt(IRCNKEY);
     dcckey=stgopt(DCCKEY);
     chtkey=stgopt(CHTKEY);
     adtkey=stgopt(ADTKEY);
     defchn=stgopt(DEFCHN);
     joinky=stgopt(JOINKY);
     surkey=stgopt(SURKEY);
     nsurkey=stgopt(NSURKEY);
     quotekey=stgopt(QUOTEKEY);
     ircrate=numopt(IRCRATE,-32767,32767);

     numservers=NSERVERS;
     for (i=0 ; i < NSERVERS ; i++) {
          setmem(&servers[i],sizeof(struct Servers_Defs),0);
          stzcpy(servers[i].name,getmsg(SERV01+i*2),SRVSIZ);
          if (strlen(servers[i].name) != 0) {
               stzcpy(servers[i].realname,srv_parse(0,servers[i].name),SRVSIZ);
               servers[i].ip=inet_addr(srv_parse(1,servers[i].name));
               servers[i].port=atoi(srv_parse(2,servers[i].name));
               if (servers[i].ip != 0) {
                    servers[i].fixed=1;
               }
               servers[i].group=numopt(GRPN01+i*2,1,1000);
          }
          else {
               servers[i].group=NOGROUP;
          }
     }
     cd=0;

     numbadwords=NADTWD;
     for (i=NADTWD-1 ; i > -1 ; i--) {
          badwords[i]=stgopt(ADTWD1+i);
          if (strlen(badwords[i]) == 0) {
               numbadwords=i;
          }
     }

     init__tcplib();
     setmbk(ircmsg);

     stzcpy(whocolor[0],stgopt(NOTOPR),TXTSIZ);
     stzcpy(whocolor[1],stgopt(YESOPR),TXTSIZ);

     stzcpy(nput,gethostname(NULL,0),HSTSIZ);
     if (strlen(nput) > 0) {
          strcat(nput,".");
     }
     strcat(nput,getdomainname(NULL,0));
     stzcpy(domainname,nput,HSTSIZ);

     listptr=(struct list *)tcp_pool_malloc(totlst*sizeof(struct list));
     list2ptr=(struct list2 *)tcp_pool_malloc(totlst*sizeof(struct list2));
     descptr=(struct desc *)tcp_pool_malloc(dscmax*sizeof(struct desc));
     pointsptr=(struct points *)tcp_pool_malloc(totlst*sizeof(struct points));

     for (i=0 ; i < totlst ; i++) {
          pointsptr[i].alpha=i;
     }

     for (i=0 ; i < nterms ; i++) {
          isondefault[i]=0;
     }
     quikfreq=10;

     rtkick(5,startlist);
     rtkick(60,listrefresh);

     if (ircrate != 0) rtkick(15,deduct);

}









/* fetch the list of channels: begin */
void EXPORT
startlist(void)
{
     int usnsav;

     if (flags&LSTBUSY) {
          if (debug) shocst("TCPIRC LIST:","hit startlist while updating");
          return;
     }

     if (debug) {
          shocst("TCPIRC LIST:","starting list w/%s.",servers[cd].name);
     }


     if (!tcfg.linkup) {
          rtkick(60,startlist);
          return;
     }

     flags|=LSTBUSY;

     tempndlist=dscmax;
     tempnlist=temphighlist=temptotpoints=0;
     for (i=0 ; i < totlst ; i++) {
          pointsptr[i].tempalpha=0;
     }

     usnsav=usrnum; usrnum=-1;

     if (servers[cd].ip != 0)
          listgotdns(0,0,0);
     else
          dnslookup(servers[cd].realname,&servers[cd].ip,dnshint,listgotdns);
     usrnum=usnsav;

}

void
listgotdns(int ret,int sockfd,int hint) /* name of the server is looked up */
{
     int usnsav;

     if (ret != 0) {
          if (debug) {
               shocst("Default Server Name: ","|%s|",servers[cd].realname);
               shocst("TCPIRC: LIST couldn't get DNS resolved.","");
          }
          if (ret == DNSTIMO) {
               shocst("TCPIRC Error","Default Server Name Unresolvable");
               nextdefault();
               rtkick(120,startlist);
               return;
          }
          flags&=~LSTBUSY;
          nextdefault();
          rtkick(60,startlist);
          return;
     }

     listsocket=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
     if (listsocket == NOSOCK) {
          if (debug) shocst("TCPIRC: LIST, no free sockets","");
          flags&=~LSTBUSY;
          rtkick(10,startlist);
          return;
     }

     listinfo.s_type=AF_INET;
     listinfo.s_port=servers[cd].port;
     listinfo.s_ip=servers[cd].ip;
     usnsav=usrnum; usrnum=-1;

     flags&=~LSTSEEN;
     if (connect(listsocket,&listinfo,sizeof(struct sockaddr)) == SOCKERR) {

          if (debug) shocst("IRC: LIST Couldn't connect to server","");
          close_socket(listsocket,CLSTMO);
          listsocket=NOSOCK;
          flags&=~LSTBUSY;
          nextdefault();
          rtkick(quikfreq,startlist);
          connecttries++;
          if (connecttries > 10) quikfreq=30;
          if (connecttries > 20) quikfreq=60;
          if (connecttries > 30) quikfreq=120;
          if (connecttries > 40) quikfreq=300;
     }

     else {
          setntfy(listsocket,EVTFIRST,list_ntfy);

          usrnum=usnsav;
     }
}


/* something happens on the socket */
void
list_ntfy(int sockfd,word what)
{
     int rcvd;
     int i;
     clrprf();

     switch (what) {


     case EVTCONN:
          for (i=0 ; i < NIKSIZ-1 ; i++) {
               defnam[i]=random(26)+'A';
          }
          defnam[NIKSIZ-1]=0;

          setntfy(listsocket,EVTTALK,list_ntfy);
          sprintf(vdatmp,"USER %s %s %s :%s\r\n",defnam,domainname,
                  srv_parse(0,servers[cd].realname),tcfg.id_root[0] ? tcfg.id_root : "root");
          send(listsocket,spr("NICK %s\r\n",defnam),strlen(defnam)+7,0);
          stzcpy(sendbuff,vdatmp,100);
          send(listsocket,sendbuff,strlen(sendbuff),0);
          send(listsocket,"LIST\r\n",6,0);
          if (debug) shocst("IRC: LIST connected, starting","");
          break;

     case EVTDATA:
     case EVTPOLL:
          do {
               rcvd=recv2(listsocket,vdatmp,RCVSIZ,MSG_LINE);
               if (rcvd > 0) {
                    processlist(vdatmp);
               }
          } while (rcvd > 0);
          if (temptotpoints > totpoints) {
               totpoints=temptotpoints;
               nlist=tempnlist;
               ndlist=tempndlist;
               for (i=0 ; i < totpoints ; i++) {
                    pointsptr[i].alpha=pointsptr[i].tempalpha;
               }
          }
          break;
     case EVTCLOSE:
          if (debug) shocst("IRC: LIST closed(1)","");

          if (flags&LSTDONE) {
               flags&=~LSTDONE;
               flags&=~LSTBUSY;
               listsocket=NOSOCK;

               if (debug) shocst("IRC: LIST complete1.","%d (or less) channels, %d with descriptions.",ndlist,nlist);
               break;
          }

          if (listsocket != NOSOCK) {
               close_socket(listsocket,CLSTMO);
               listsocket=NOSOCK;
               if ((flags&LSTBUSY) || temptotpoints == 0) {
                    nextdefault();
                    rtkick(quikfreq,startlist);
                    connecttries++;
                    if (connecttries > 10) {
                         quikfreq=30;
                    }
                    if (connecttries > 20) {
                         quikfreq=60;
                    }
                    if (debug) shocst("IRC: LIST incomplete.","%d (or less) channels, %d with descriptions.",tempndlist,tempnlist);
               }

               else if (debug) shocst("IRC: LIST complete2.","%d (or less) channels, %d with descriptions.",ndlist,nlist);

               flags&=~LSTBUSY;
               break;
          }
     case EVTGONE:
          if (debug) shocst("IRC: LIST closed(2)","");
          flags&=~LSTBUSY;
          close_socket(sockfd,CLSTMO);
          if (sockfd == listsocket) {
               listsocket=NOSOCK;
          }
          break;
     }
}

/* a line from the server */
void
processlist(char *where)
{
     int command;

     if (!(flags&LSTSEEN) && where[0] == ':') {
          check_dualdefault(servers[cd].realname,where+1);
          flags|=LSTSEEN;
     }

     if (sameto("PING ",where)) {
          pong(listsocket,where+5);
          return;
     }

     parse(where+strlen(servers[cd].realname)+2,0);

     command=0;
     if (numwords > 1) {
          command=atoi(words[0]);
     }

     if (command == 322) {
          proclist();
     }

     if (command == 323) {
          if (debug) shocst("TCPIRC LIST COMPLETE","ttp=%d",temptotpoints);
          totpoints=temptotpoints;
          nlist=tempnlist;
          ndlist=tempndlist;
          highlist=temphighlist;
          for (i=0 ; i < totpoints ; i++) {
               pointsptr[i].alpha=pointsptr[i].tempalpha;
          }
          temptotpoints=tempnlist=temphighlist=0;
          tempndlist=dscmax;
          flags&=~LSTBUSY;
          flags|=LSTDONE;
          close_socket(listsocket,CLSTMO);
          listsocket=NOSOCK;
          rtkick(lsfreq,startlist);
     }

}













/* refresh a part of the channel list over the connection of some user */
void
listrefresh(void)
{
     if (!tcfg.linkup) {
          rtkick(60,listrefresh);
          return;
     }
     if (lastused < 0 || lastused > nterms-1) {
          lastused=0;
          rtkick(30,listrefresh);
          return;
     }

     if (flags&LSTBUSY) {
          if (debug) shocst("IRC Refresh: Waiting for LIST","LIST is being updated, I must wait");
          rtkick(30,listrefresh);
          return;
     }



     for (i=lastused+1,j=-1 ; i < nterms ; i++) {
          if (isondefault[i]) {
               j=i;
               i=MAXTRM;
          }
     }
     if (j == -1) {
          for (i=0 ; i < lastused+1 ; i++) {
               if (isondefault[i]) {
                    j=i;
                    i=MAXTRM;
               }
          }
          if (j == -1) {
               if (debug) shocst("IRC Refresh: No users on default","");
               lastused=0;
               rtkick(30,listrefresh);
               return;
          }
     }



     lastused=j;
     tempptr=(struct userinfo *)vdaoff(j);



     stzcpy(sendbuff,"LIST ",6);
     for (i=0 ; i < fchunk ; i++) {
          k=lastchunk+i;
          if (k < nlist) {
               strcat(sendbuff,spr("#%s,",listptr[k].name));
          }
          else {
               i=fchunk;
          }
     }

     if (debug) shocst("TCPIRC Refresh: IRC user on default","User: %d String: %-30.30s",j,sendbuff);

     if (tempptr->mysocket < 1) {
          shocst("TCPIRC ERROR","sockfd of %d in listrefresh",tempptr->mysocket);
          rtkick(10,listrefresh);
          return;
     }

     strcat(sendbuff,spr("%s\r\n",defchn));
     send(tempptr->mysocket,sendbuff,strlen(sendbuff),0);

     prelastchunk=lastchunk;
     lastchunk+=fchunk;
     if (lastchunk > nlist) {
          lastchunk=0;
     }
     rtkick(10,listrefresh);

}








/* user input */
int EXPORT
ircinp(void)
{
     int fiddle,i;

     ircptr->idletick=ticker;
     fiddle=0;

     clrprf();

     setmbk(ircmsg);

     switch (usrptr->substt) {
     case ENTRY:
          if (!check_surcharge(usrnum) ||
              (!(usrptr->cltptr->flags&CRDXMT) && ircrate > 0 && usaptr->creds == 0)) {
               prfmsg(OUTCRD);
               outprf(usrnum);
               return(0);
          }
          if (haskey(ircnkey) && !(usrptr->flags&MASTER)) {
               prfmsg(NOKEY);
               outprf(usrnum);
               return(0);
          }

          isondefault[usrnum]=0;
          setmem(vdaptr,sizeof(struct userinfo),0);
          stzcpy(vdaptr,"CM:IRC: (Starting)",40);
          ircptr->myflags&=~(ACTIVE|JOINED);
          ircptr->myflags|=NEWNAMS;

          ircptr->starttick=ticker;
          ircptr->firsttime=0;
          btumil(usrnum,ircinpl);

          setbtv(ircbtv);
          if (obtbtv(&savedata,usaptr->userid,0,5)) {
               stzcpy(ircptr->nickname,savedata.nickname,NIKSIZ);
               stzcpy(ircptr->channame,savedata.startchan,CHNSIZ);
               stzcpy(ircptr->userinfo,savedata.userinfo,INFSIZ);
               stzcpy(ircptr->servername,savedata.group,SRVSIZ);
               ircptr->servergroup=atoi(savedata.group);
          }
          else {
               stzcpy(savedata.userid,usaptr->userid,UIDSIZ);
               stzcpy(savedata.nickname,usaptr->userid,NIKSIZ);
               stzcpy(savedata.startchan,defchn,CHNSIZ);
               stzcpy(savedata.userinfo,"[No information supplied by user]",INFSIZ);
               stzcpy(savedata.group,"1",50);
               if (!dinsbtv(&savedata)) {
                    shocst("TCPIRC Error: Duplicate BTV","UID: %s",usaptr->userid);
                    rstbtv();
                    return(0);
               }
               ircptr->firsttime=1;
               usrptr->substt=EDITOR;
               btuinj(usrnum,CRSTG);
               rstbtv();
               return(1);
          }
          rstbtv();

          if (haskey(joinky)) {
               stzcpy(ircptr->defaultchan,savedata.startchan,CHNSIZ);
          }
          else {
               stzcpy(ircptr->defaultchan,defchn,CHNSIZ);
          }
          stzcpy(ircptr->channame,ircptr->defaultchan,CHNSIZ);


          stzcpy(ircptr->userid,usaptr->userid,UIDSIZ);
          stzcpy(ircptr->email,(*tcfg.uid2alias)(usaptr->userid),30);

          ircptr->listnum=defmin;
          prfmsg(IRCINT);
          prfmsg(CHOSLG2);
          outprf(usrnum);
          usrptr->substt=ASKSRV;
          return(1);
     case ASKSRV:
          if (usrptr->flags&INJOIP) {
               prfmsg(CHOSLG2);
               outprf(usrnum);
               return(1);
          }
          if (sameas(input,"X")) {
               return(0);
          }
          if (sameas(input,"?")) {
               prfmsg(STAHLP);

               for (i=0 ; i < numservers ; i++) {
                    if (servers[i].name[0] != 0 && servers[i].group != NOGROUP)
                         prfmsg(STAHLP2,servers[i].name,servers[i].group);
               }
               prf("\r");
               prfmsg(CHOSLG2);
               outprf(usrnum);
               return(1);
          }
          if (sameas(input,"E")) {
               usrptr->substt=EDITOR;
               btuinj(usrnum,CRSTG);
               return(1);
          }
          k=atoi(margv[0]);
          if (margc == 0) {
               k=ircptr->servergroup;
               fiddle=1;
          }

          ircptr->serverport=defprt;

          if (k > 0 && strchr(margv[0],'.') == NULL) {
               for (i=NSERVERS-1,j=-1 ; i > -1 ; i--) {
                    if (servers[i].group == k && k != NOGROUP) {
                         j=i;
                    }
               }
               if (j == -1) {
                    prfmsg(BADGRP);
                    outprf(usrnum);
                    usrptr->substt=ENTRY;
                    return(1);
               }
               if (debug) {
                    shocst("TCPIRC Debug: server choice","user: %d servnum: %d - %20.20s",k,j,servers[j].name);
               }

               stzcpy(ircptr->servername,servers[j].realname,SRVSIZ);
               ircptr->servernum=j;
               ircptr->servergroup=servers[j].group;
               ircptr->serverport=servers[j].port;
          }

          else if (margc == 0) {
               ircptr->servernum=-1;
               ircptr->servergroup=0;
          }
          else {
               rstrin();
               stzcpy(ircptr->servername,input,SRVSIZ);
               ircptr->servergroup=0;
               prfmsg(CHOPRT);
               outprf(usrnum);
               usrptr->substt=ASKPORT;
               return(1);
          }

          fiddle++;
     case ASKPORT:
          if (usrptr->flags&INJOIP) {
               prfmsg(CHOPRT);
               outprf(usrnum);
               return(1);
          }
          if (fiddle == 0) {
               if (sameas(input,"X")) {
                    usrptr->substt=ASKSRV;
                    prfmsg(CHOSLG2);
                    outprf(usrnum);
                    return(1);
               }
               if (sameas(input,"?")) {
                    prfmsg(PRTHLP);
                    prfmsg(CHOPRT);
                    outprf(usrnum);
                    return(1);
               }
               ircptr->serverport=atoi(input);
               if (ircptr->serverport < 1) {
                    ircptr->serverport=defprt;
               }
          }

          if (fiddle < 2) {
               prfmsg(NIKPRO);
               outprf(usrnum);
               usrptr->substt=ASKNICK;
               return(1);
          }



     case ASKNICK:
          if (usrptr->flags&INJOIP) {
               prfmsg(NIKPRO);
               outprf(usrnum);
               return(1);
          }
          if (sameas(input,"X")) {
               lostcarr();
               usrptr->substt=ENTRY;
               return(1);
          }
          if (sameas(input,"?")) {
               prfmsg(NIKHLP);
               prfmsg(NIKPRO);
               outprf(usrnum);
               return(1);
          }
          if (fiddle < 2) {
               rstrin();
               if (margc == 0) {
                    prfmsg(NIKPRO);
                    outprf(usrnum);
                    return(1);
               }
          }
          if (fiddle) {
               newnickname(ircptr->nickname);
          }
          else {
               newnickname(input);
          }
          prfmsg(HOWDIS);
     case RECONN:
          if (sameas(input,"X")) {
               lostcarr();
               return(0);
          }

          prfmsg(IRCAT2,ircptr->servername);
          outprf(usrnum);

          ircptr->myflags&=~DNSDONE;
          usrptr->substt=WAITCON;
          if (ircptr->servergroup > 0 && servers[ircptr->servernum].ip != 0) {
               ircptr->serverip=servers[ircptr->servernum].ip;
               gotdns(0,0,0);
          }
          else {
               dnslookup(ircptr->servername,&ircptr->serverip,dnshint,gotdns);
          }
          return(1);
     case ONLINE:
          if (usrptr->flags&INJOIP) {
               if (usrptr->flags&ABOIP) {
                    if (ircptr->myflags&LISTING) {
                         ircptr->flushing=1;
                    }
               }
               return(1);
          }
          rstrin();
          tmpptr=input;
          tmpptr+=strlen(input);
          tmpptr--;
          if (*tmpptr == '^' && carabt) {
               break;
          }
          if (sameas(input,"X")) {
               send(ircptr->mysocket,"QUIT\r\n",6,0);
               lostcarr();
               return(0);
          }
          if (!(ircptr->myflags&JOINED)) {
               prfmsg(NOTYET);
               outprf(usrnum);
               break;
          }

          ircptr->myflags|=ACTIVE;

          if (sameas(input,"help") || sameas(input,"?")) {
               prfmsg(IRCHLP);
               outprf(usrnum);
               break;
          }







          if (sameas(input,"debug") && (usrptr->flags&MASTER)) {
               debug=1-debug;
               if (debug == 0) {
                    prf("Debug mode OFF\r");
                    outprf(usrnum);
               }
               else {
                    prf("Debug mode ON\r");
                    outprf(usrnum);
               }
               break;
          }
          if (sameas(input,"/ircstats") && (usrptr->flags&MASTER)) {
               prf("\r\r");
               prf("defsrv: |%s|\r",servers[cd].name);
               prf("nd: %d nl: %d hl: %d tn: %d tl: %d ttp: %d\r\r",
                   ndlist,nlist,highlist,tempnlist,tempndlist,temptotpoints);

               for (i=0 ; i < nterms ; i++,othptr++) {
                    othptr=&user[i];
                    if (othptr->state == ircstate) {
                         tempptr=(struct userinfo *)vdaoff(i);
                         prf("%d. |%s| (%d)\r",i,tempptr->servername,isondefault[i]);
                    }
               }
               prf("\r");
               for (i=0 ; i < ircptr->numhere ; i++) {
                    prf("%d. %s  ",i,ircptr->whoishere[i]);
               }
               prf("\r");
               outprf(usrnum);
               break;
          }



          if (*input == '|' && (usrptr->flags&MASTER) && sameas(bturno,DEVREG)) {
               send(ircptr->mysocket,spr("%.100s\r\n",input+1),strlen(input)+1,0);
               break;
          }



          if (sameto("FORGET ",input) || sameto("/F ",input)) {
               j=7;
               if (*input == '/') {
                    j=3;
               }
               if (sameas(input+j,ircptr->nickname)) {
                    prfmsg(FRGYOU);
                    outprf(usrnum);
                    break;
               }
               if (input[j] == '?') {
                    prfmsg(FORHED,ircptr->numforget);
                    for (i=0 ; i < ircptr->numforget ; i++) {
                         prfmsg(FORLST,i+1,ircptr->forget[i]);
                    }
                    outprf(usrnum);
                    break;
               }
               if (ircptr->numforget == MAXFOR) {
                    prfmsg(FRGMAX);
                    outprf(usrnum);
                    break;
               }

               k=-1;
               for (i=0 ; i < ircptr->numforget ; i++) {
                    if (sameas(ircptr->forget[i],input+j)) {
                         prfmsg(FRGREP,input+j);
                         k=1;
                    }
               }
               if (k == -1) {
                    stzcpy(ircptr->forget[ircptr->numforget],input+j,NIKSIZ);
                    ircptr->numforget++;
                    prfmsg(FORGET,input+j);
               }
               outprf(usrnum);
               break;
          }


          if (sameto("REMEMBER ",input)) {
               j=-1;
               for (i=0 ; i < ircptr->numforget ; i++) {
                    if (sameas(ircptr->forget[i],input+9)) {
                         j=i;
                    }
               }
               if (j == -1) {
                    prfmsg(REMNOT,input+9);
               }
               else {
                    stzcpy(ircptr->forget[j],ircptr->forget[ircptr->numforget-1],NIKSIZ);
                    ircptr->numforget--;
                    prfmsg(REMBER,input+9);
               }
               outprf(usrnum);
               break;
          }

          if (sameto("NICK ",input)) {
               newnickname(input+5);
               send(ircptr->mysocket,spr("NICK %s\r\n",ircptr->nickname),strlen(ircptr->nickname)+7,0);
               break;
          }


          if (sameto("UPLOAD ",input)) {
               if (!haskey(dcckey)) {
                    prfmsg(DCCNOK);
                    outprf(usrnum);
                    break;
               }

               freespace=dskfre(0);
               if ((long)dccfre<<20 > freespace) {
                    prfmsg(DCCDSK);
                    outprf(usrnum);
                    break;
               }




               tmpptr=input+7;
               if (rsvnam(tmpptr) || strchr(tmpptr,':') != NULL ||
                   strchr(tmpptr,'\\') != NULL ||
                   strstr(tmpptr,"..") != NULL) {
                    prfmsg(DCCULHLP);
                    outprf(usrnum);
                    break;
               }

               stzcpy(ircptr->dcculname,tmpptr,FILSIZ);
               fileup(tmpptr,"?",dccupload);
               outprf(usrnum);
               ircptr->dccullen=0; break;
          }


          if (sameto("DCCSEND ",input)) {
               if (!haskey(dcckey)) {
                    prfmsg(DCCNOK);
                    outprf(usrnum);
                    break;
               }
               if (ircptr->dccsock > 0 || (ircptr->myflags&DCCXFR)) {
                    prfmsg(TWODCC);
                    outprf(usrnum);
                    break;
               }

               if (ircptr->dccullen == 0) {
                    prfmsg(DCCULHLP);
                    outprf(usrnum);
                    break;
               }

               tmpptr=input+8;

               ircptr->dcculfsf=0;
               ircptr->dcculport=usrnum+ULPORT;
               ircptr->dccsock=tcpsrvdef(ircptr->dcculport,1,dccul_ntfy);
               if (ircptr->dccsock < 0) {
                    ircptr->dcculport=0;
                    prfmsg(DCCULNO);
                    outprf(usrnum);
                    break;
               }
               tcpsethint(ircptr->dccsock,usrnum);
               stzcpy(sendbuff,spr("%s%.10s :",ircptr->priv,tmpptr),120);
               strcat(sendbuff,spr("\1DCC SEND %-.13s %s ",ircptr->dcculname,l2as(tcfg.baseip)));
               strcat(sendbuff,spr("%d %s\r\n",ircptr->dcculport,l2as(ircptr->dccullen)));
               send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
               prfmsg(DCCULOK);
               outprf(usrnum);
               break;
          }
          if (sameas("DCCCANCEL",input)) {
               if (ircptr->dcculport > 0) {
                    tempptr=ircptr;
                    closedccul(ircptr->dccsock);
                    prfmsg(DCCCCAN);
               }
               else {
                    prfmsg(DCCCNOT);
               }
               outprf(usrnum);
               break;
          }
          if (sameas("DCC",input)) {
               if (!haskey(dcckey)) {
                    prfmsg(DCCNOK);
                    outprf(usrnum);
                    break;
               }

               freespace=dskfre(0);
               if ((long)dccfre<<20 > freespace) {




                    prfmsg(DCCDSK);
                    outprf(usrnum);
                    break;
               }
               if (ircptr->dccsock > 0 || (ircptr->myflags&DCCXFR)) {
                    prfmsg(TWODCC);
               }
               else if (ircptr->dccip == 0) {
                    prfmsg(NOTDCC);
               }
               else if (ticker-ircptr->dccticker > DCCWAIT) {
                    prfmsg(TOOLTE);
               }
               else {
                    ircptr->dccsock=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
                    if (ircptr->dccsock < 0) {
                         prfmsg(SOCKNO);
                    }
                    else {
                         prfmsg(DCCSTA);
                         ircptr->dccsockinfo.s_type=AF_INET;
                         ircptr->dccsockinfo.s_port=ircptr->dccport;
                         ircptr->dccsockinfo.s_ip=ircptr->dccip;
                         k=connect(ircptr->dccsock,&ircptr->dccsockinfo,sizeof(struct sockaddr));
                         if (k == SOCKERR) {
                              prf(tcperror(tcp_errcode));
                              prfmsg(NOOPEN);
                              close_socket(ircptr->dccsock,CLSTMO);
                              ircptr->dccsock=NOSOCK;
                              ircptr->myflags&=~DCCXFR;
                         }
                         else {
                              ircptr->dccfile=fopen(spr("TCPIRC\\TCPIR%d.FIL",usrnum),"wb");
                              ircptr->dccfilesofar=0;
                              ircptr->myflags|=DCCXFR;
                              setntfy(ircptr->dccsock,EVTFIRST,dcc_ntfy);
                              tcpsethint(ircptr->dccsock,usrnum);
                         }
                    }
               }
               outprf(usrnum);
               break;
          }

          if (sameas("DCCCHAT",input)) {
               if (!haskey(chtkey)) {
                    prfmsg(CHTNOK);
                    outprf(usrnum);
                    break;
               }
               if (ircptr->chatsock > 0 || (ircptr->myflags&DCCCHT)) {
                    prfmsg(TWOCHT);
               }
               else if (ircptr->chatip == 0) {
                    prfmsg(NOCHAT);
               }

               else if (ticker-ircptr->chatticker > DCCWAIT) {
                    prfmsg(TOOLTE);
               }
               else {
                    ircptr->chatsock=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
                    if (ircptr->chatsock < 0) {
                         prfmsg(SOCKNO);
                    }
                    else {
                         prfmsg(CHTSTA);
                         ircptr->chatsockinfo.s_type=AF_INET;
                         ircptr->chatsockinfo.s_port=ircptr->chatport;
                         ircptr->chatsockinfo.s_ip=ircptr->chatip;
                         k=connect(ircptr->chatsock,&ircptr->chatsockinfo,sizeof(struct sockaddr));
                         if (k == SOCKERR) {
                              prf(tcperror(tcp_errcode));
                              prfmsg(NOOPEN);
                              close_socket(ircptr->chatsock,CLSTMO);
                              ircptr->chatsock=NOSOCK;
                              ircptr->myflags&=~DCCCHT;
                         }
                         else {
                              ircptr->myflags|=DCCCHT;
                              setntfy(ircptr->chatsock,EVTFIRST,dcc_ntfy);
                              tcpsethint(ircptr->chatsock,usrnum);
                         }
                    }
               }
               outprf(usrnum);
               break;
          }

          if (sameto("/DCC ",input)) {
               if (!haskey(chtkey)) {
                    prfmsg(CHTNOK);
                    outprf(usrnum);
                    break;
               }
               if (ircptr->chatsock < 1 || !(ircptr->myflags&DCCCHT)) {
                    prfmsg(CHTYET);
                    outprf(usrnum);
                    break;
               }
               send(ircptr->chatsock,input+5,strlen(input)-5,0);
               send(ircptr->chatsock,"\n",1,0);
               break;
          }

          if (sameto("action ",input)) {
               stzcpy(sendbuff,spr("%s%s :\1ACTION ",ircptr->priv,ircptr->channame),120);
               strcat(sendbuff,input+7);
               strcat(sendbuff,"\1\r\n");
               send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
               prfmsg(SNDACT,ircptr->nickname,input+7);
               outprf(usrnum);
               break;
          }
          if (sameto("/a ",input)) {
               stzcpy(sendbuff,spr("%s%s :\1ACTION ",ircptr->priv,ircptr->channame),120);
               strcat(sendbuff,input+3);
               strcat(sendbuff,"\1\r\n");
               send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
               break;
          }

          if (sameto("whois ",input) || sameto("/w ",input)) {
               if (sameto("whois *",input) || sameto("/w *",input)) {
                    break;
               }
               j=6;
               if (*input == '/') {
                    j=3;
               }
               if (input[j] == '#') {
                    ircptr->myflags|=NEWNAMS;
                    ircptr->myflags|=LISTING;
                    stzcpy(sendbuff,spr("LIST %.40s\r\n",input+j),50);
                    send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
                    stzcpy(sendbuff,spr("NAMES %.40s\r\n",input+j),50);
                    send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
               }
               else {
                    stzcpy(sendbuff,spr("WHOIS %.10s\r\n",input+j),30);
                    send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
               }
               break;
          }
          if (sameto("whisper to ",input)) {
               parsin();
               if (margc > 2) {
                    stzcpy(sendbuff,spr("%s%.64s :",ircptr->priv,margv[2]),120);
                    for (i=3 ; i < margc ; i++) {
                         strcat(sendbuff,margv[i]);
                         strcat(sendbuff," ");
                    }
                    strcat(sendbuff,"\r\n");
                    send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
                    prfmsg(WHSSNT);
                    outprf(usrnum);
               }
               break;
          }

          if (sameas("CTCP ON",input)) {
               prfmsg(CTCPON);
               outprf(usrnum);
               ircptr->myflags|=CTCPOK;
               break;
          }
          if (sameas("CTCP OFF",input)) {
               prfmsg(CTCPOF);
               outprf(usrnum);
               ircptr->myflags&=~CTCPOK;
               break;
          }

          if (ircptr->myflags&CTCPOK) {
               if (findctcp()) {
                    break;
               }
          }

          if (sameas("main",input) || sameas("/m",input)) {
               if (ircptr->channame[0] != 0) {
                    send(ircptr->mysocket,spr("PART %s\r\n",ircptr->channame),strlen(ircptr->channame)+7,0);
               }
               send(ircptr->mysocket,spr("JOIN %s\r\n",defchn),strlen(defchn)+7,0);
               ircptr->myflags|=NEWNAMS;
               ircptr->chantopic[0]=0;
               stzcpy(ircptr->channame,defchn,40);
               break;
          }

          if (sameto("myinfo ",input)) {
               stzcpy(ircptr->userinfo,input+7,254);
               prfmsg(USRUPD);
               outprf(usrnum);
               break;
          }

          if (sameto("join ",input) || sameto("/j ",input)) {
               if (!haskey(joinky)) {
                    prfmsg(NOJOIN);
                    outprf(usrnum);
                    break;
               }

               parsin();
               if (margc < 2) {
                    break;
               }
               ircptr->myflags|=NEWNAMS;
               ircptr->chantopic[0]=0;
               ircptr->numhere=0;

               if (ircptr->channame[0] != 0) {
                    send(ircptr->mysocket,spr("PART %s\r\n",ircptr->channame),strlen(ircptr->channame)+7,0);
               }

               if (*margv[1] == '#' || *margv[1] == '&') {
                    stzcpy(sendbuff,"JOIN ",6);
                    strcat(sendbuff,margv[1]);
                    strcat(sendbuff,"\r\n");
                    send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
                    stzcpy(ircptr->channame,margv[1],40);
               }
               else {
                    stzcpy(sendbuff,"JOIN #",8);
                    strcat(sendbuff,margv[1]);
                    strcat(sendbuff,"\r\n");
                    send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
                    ircptr->channame[0]='#';
                    stzcpy(ircptr->channame+1,margv[1],39);
               }
               break;
          }


          i=3;

          if (sameas("quit",input)) {
               prfmsg(CLOCON);
               outprf(usrnum);
               isondefault[usrnum]=0;
               ircptr->myflags&=~JOINED;
               ircptr->myflags|=QUITING;
               i=1;
          }
          if (sameto("quit ",input)) {
               prfmsg(CLOCON);
               outprf(usrnum);
               isondefault[usrnum]=0;
               ircptr->myflags&=~JOINED;
               ircptr->myflags|=QUITING;
               stzcpy(nput,"QUIT :",10);
               strcat(nput,input+5);
               strcat(nput,"\r\n");
               i=2;
          }


          if (sameas("/FLUSH",input) && ircptr->servergroup != DEFGROUP) {
               ircptr->flushing=1;
               prf(">>> Flushing LIST output <<<\r");
               outprf(usrnum);
               TRACE("flush");
               break;
          }


          if (sameto("QLIST",input) && ircptr->servergroup == DEFGROUP) {
               ircptr->myflags|=SHORTLST;
               ircptr->listat=ircptr->counter=ircptr->listalph=ircptr->flushing=0;
               ircptr->listsearch[0]=0;
               if (strlen(input) == 7) {
                    ircptr->listalph=input[6];
               }
               if (strlen(input) > 7) {
                    stzcpy(ircptr->listsearch,input+6,15);
               }
               btuinj(usrnum,CYCLE);
               break;
          }

          if (sameto("LISTNUM ",input)) {
               parsin();
               ircptr->listnum=atoi(margv[1]);
               prfmsg(LSTNUM,ircptr->listnum);
               outprf(usrnum);
               break;
          }

          if (sameto("LIST",input)) {
               if (ircptr->servergroup == DEFGROUP) {
                    ircptr->myflags&=~SHORTLST;
                    ircptr->listat=ircptr->counter=ircptr->listalph=ircptr->flushing=0;
                    ircptr->listsearch[0]=0;
                    if (strlen(input) == 6) {
                         ircptr->listalph=input[5];
                    }
                    if (strlen(input) > 6) {
                         stzcpy(ircptr->listsearch,input+5,15);
                    }
                    btuinj(usrnum,CYCLE);
                    break;
               }

               if (sameas("LIST",input)) {
                    ircptr->flushing=0;
                    i=2;
                    stzcpy(nput,"LIST\r\n",10);
                    ircptr->myflags|=LISTING;
               }
          }




          if (sameas("MOTD",input)) {
               strcpy(nput,"MOTD\r\n");
               i=2;
          }



          if (sameto("TOPIC ",input)) {
               stzcpy(nput,spr("TOPIC %s :",ircptr->channame),100);
               strcat(nput,input+6);
               strcat(nput,"\r\n");
               stzcpy(ircptr->chantopic,input+6,TOPSIZ);
               i=2;
          }
          if (sameto("INVITE ",input)) {
               parsin();
               if (margc > 1) {
                    stzcpy(nput,spr("INVITE %.10s %s\r\n",margv[1],ircptr->channame),100);
                    i=2;
               }
               prfmsg(INVUSR,margv[1]);
               outprf(usrnum);
          }
          if (sameto("KICK ",input) || sameto("UNINVITE ",input)) {
               parsin();
               if (margc < 2) {
                    break;
               }
               stzcpy(nput,spr("KICK %s %.10s",ircptr->channame,margv[1]),100);
               if (margc > 2) {
                    strcat(nput," :");
                    for (i=2 ; i < margc ; i++) {
                         strcat(nput,margv[i]);
                         strcat(nput," ");
                    }
               }
               strcat(nput,"\r\n");
               kickuser(margv[1]);
               prfmsg(KIKUSR,margv[1]);
               i=2;
          }
          if (sameto("MODE ",input)) {
               send(ircptr->mysocket,input,strlen(input),0);
               send(ircptr->mysocket,"\r\n",2,0);
               if (strlen(ircptr->channame) > 1) {
                    stzcpy(nput,spr("NAMES %s\r\n",ircptr->channame),50);
               }
               i=2;
          }
          if (sameto("HELP OPER",input)) {
               prfmsg(OPRHLP2);
               outprf(usrnum);
               i=0;
          }
          if (sameto("HELP ADV",input)) {
               prfmsg(ADVHLP3);
               outprf(usrnum);
               i=0;
          }
          if (sameas("HELP LIST",input)) {
               prfmsg(LSTHLP);
               outprf(usrnum);
               i=0;
          }


          if (sameto("AWAY",input)) {
               if (strlen(input) == 4) {
                    i=1;
               }
               else {
                    parsin();
                    stzcpy(nput,"AWAY :",100);
                    for (i=1 ; i < margc ; i++) {
                         strcat(nput,margv[i]);
                         strcat(nput," ");
                    }
                    i=2;
               }
          }

          if (sameto("/QUOTE",input) && haskey(quotekey)) {
               if (margc > 1) {
                    stzcpy(nput,skpwht(skpwrd(input)),64);
                    prfmsg(QUOTING,nput);
                    outprf(usrnum);
                    if (strlen(nput) != 0) {
                         strcat(nput,"\r\n");
                         send(ircptr->mysocket,nput,strlen(nput),0);
                    }
                    ircptr->myflags|=LISTING;
                    ircptr->flushing=0;
                    break;
               }

               prfmsg(BADQUOTE);
               outprf(usrnum);
               break;
          }

          if (*input == '/') {

               if (sameto("/msg",input)) {
                    prfmsg(MSGBAD);
                    outprf(usrnum);
               }
               if (sameto("//",input)) {
                    stzcpy(fromwhom,ircptr->lastwhisper,NIKSIZ);
                    j=3;
               }
               else {
                    getnickname(input);
                    stzcpy(ircptr->lastwhisper,fromwhom,WHSSIZ);
                    j=strlen(fromwhom)+2;
               }
               stzcpy(sendbuff,spr("%s%.64s :",ircptr->priv,fromwhom),100);
               if (strlen(input) > j) {
                    strcat(sendbuff,input+j);
               }
               strcat(sendbuff,"\r\n");
               send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
               prfmsg(WHSSNT);
               outprf(usrnum);
               break;
          }

          if (*input == '>') {
               getnickname(input);
               parsin();
               k=0;
               for (i=0,j=-1 ; i < ircptr->numhere ; i++) {
                    if (sameas(ircptr->whoishere[i],margv[0]+1)) {
                         j=i;
                    }
               }
               if (j == -1) {
                    for (i=0,k=0 ; i < ircptr->numhere ; i++) {
                         if (sameto(margv[0]+1,ircptr->whoishere[i])) {
                              j=i;
                              k++;
                         }
                    }
               }

               if (j == -1) {
                    if (sameto(margv[0]+1,ircptr->nickname)) {
                         prfmsg(DIRNOM);
                         outprf(usrnum);
                         break;
                    }

                    prfmsg(DIRNOT,margv[0]+1);
                    outprf(usrnum);
                    break;
               }

               if (k > 1) {
                    prfmsg(DIRMOR,margv[0]+1);
                    outprf(usrnum);
                    break;
               }

               k=strlen(fromwhom)+2;

               stzcpy(sendbuff,spr("%s%s :",ircptr->priv,ircptr->channame),100);
               strcat(sendbuff,spr("%s: ",ircptr->whoishere[j]));
               rstrin();
               if (strlen(input) > k) {
                    strcat(sendbuff,input+k);
               }
               strcat(sendbuff,"\r\n");
               send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
               prfmsg(MSGSNT);
               outprf(usrnum);
               break;
          }




          if (*input == 0) {
               if (ircptr->channame[0] == 0) {
                    prfmsg(ONNONE);
                    outprf(usrnum);
                    break;
               }

               chaninfo();
               i=2;
          }


          switch (i) {
          case 1:
               send(ircptr->mysocket,input,strlen(input),0);
               send(ircptr->mysocket,"\r\n",2,0);
               break;
          case 2:
               send(ircptr->mysocket,nput,strlen(nput),0);
               break;
          case 3:
               if (ircptr->channame[0] != 0) {
                    if (ircptr->numhere == 0) {
                         prfmsg(IALONE);
                    }
                    else {
                         prfmsg(MSGSNT);
                    }
                    outprf(usrnum);
                    stzcpy(sendbuff,spr("%s%s :",ircptr->priv,ircptr->channame),100);
                    strcat(sendbuff,input);
                    send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
                    send(ircptr->mysocket,"\r\n",2,0);
                    break;
               }
               prfmsg(ONNONE);
               outprf(usrnum);
          }

          stzcpy(&ircptr->cminfo[8],spr("%s on %.15s",ircptr->nickname,ircptr->channame),30);
          return(1);
     case WAITCON:
          if (sameas(input,"X")) {
               lostcarr();
               usrptr->substt=ENTRY;
               return(1);
          }
          prfmsg(NOTYET);
          outprf(usrnum);
          return(1);
     case NEWNICK:
          if (usrptr->flags&INJOIP) {
               prfmsg(REPEAT2);
               outprf(usrnum);
               return(1);
          }
          if (sameas(input,"X")) {
               lostcarr();
               return(0);
          }
          rstrin();
          if (margc == 0) {
               prfmsg(REPEAT2);
               outprf(usrnum);
               return(1);
          }

          newnickname(input);

          stzcpy(sendbuff,spr("USER %s %s ",ircptr->email,domainname),100);
          strcat(sendbuff,spr("unknown :%.30s\r\n",ircptr->userid));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          send(ircptr->mysocket,spr("NICK %.10s\r\n",ircptr->nickname),strlen(ircptr->nickname)+7,0);

          send(ircptr->mysocket,spr("JOIN %s\r\n",ircptr->defaultchan),strlen(ircptr->defaultchan)+7,0);

          stzcpy(ircptr->channame,ircptr->defaultchan,CHNSIZ);
          usrptr->substt=ONLINE;
          return(1);

     case NOSERV:
     case LOSTCON:
          lostcarr();
          return(0);

     case LEAVE:
          return(0);
     case EDITOR:
          setbtv(ircbtv);
          if (!obtbtv(&ircptr->savedata,usaptr->userid,0,5)) {
               shocst("TCPIRC ERROR","No BTV data for %s.",usaptr->userid);
               rstbtv();
               return(0);
          }
          prf("\f");
          if (!ircptr->firsttime) {
               prfmsg(SUPINF);
          }
          prfmsg(GETNIK,ircptr->savedata.nickname);
          outprf(usrnum);
          usrptr->substt=EDNICK;
          rstbtv();
          return(1);
     case EDNICK:
          if (usrptr->flags&INJOIP) {
               prfmsg(GETNIK,ircptr->savedata.nickname);
               outprf(usrnum);
               return(1);
          }
          if (sameas(input,"X")) {
               usrptr->substt=ENTRY;
               return(1);
          }
          if (sameas(input,"?")) {
               prfmsg(NIKHLP);
               prfmsg(GETNIK,ircptr->savedata.nickname);
               outprf(usrnum);
               return(1);
          }
          if (strlen(input) > 0) {
               newnickname(input);
               stzcpy(ircptr->savedata.nickname,ircptr->nickname,NIKSIZ);
          }
          if (ircptr->firsttime) {
               usrptr->substt=ENTRY;
               btuinj(usrnum,CRSTG);
          }
          else {
               prfmsg(GETCHN,ircptr->savedata.startchan);
               outprf(usrnum);
               usrptr->substt=EDCHAN;
          }
          return(1);
     case EDCHAN:
          if (usrptr->flags&INJOIP) {
               prfmsg(GETCHN,ircptr->savedata.startchan);
               outprf(usrnum);
               return(1);
          }
          if (sameas(input,"X")) {
               usrptr->substt=ENTRY;
               return(1);
          }
          if (sameas(input,"?")) {
               prfmsg(CHAHLP,defchn);
               prfmsg(GETCHN,ircptr->savedata.startchan);
               outprf(usrnum);
               return(1);
          }
          if (strlen(input) > 0) {
               if (*input == '#' || *input == '&') {
                    stzcpy(ircptr->savedata.startchan,input,CHNSIZ);
               }
               else {
                    ircptr->savedata.startchan[0]='#';
                    stzcpy(ircptr->savedata.startchan+1,input,CHNSIZ);
               }
          }
          if (margc != 0 && strlen(input) > 0) {
               rstrin();
               stzcpy(ircptr->savedata.userinfo,input,INFSIZ);
          }
          prfmsg(GETGRP,ircptr->savedata.group);
          outprf(usrnum);
          usrptr->substt=EDGROUP;
          return(1);
     case EDGROUP:
          if (usrptr->flags&INJOIP) {
               prfmsg(GETGRP,ircptr->savedata.group);
               outprf(usrnum);
               return(1);
          }
          if (sameas(input,"X")) {
               usrptr->substt=ENTRY;
               return(1);
          }
          if (sameas(input,"?")) {
               prfmsg(GRPHLP);
               prfmsg(GETGRP,ircptr->savedata.group);
               outprf(usrnum);
               return(1);
          }
          j=1;
          if (strlen(input) < 4 && atoi(input) > 0) {
               k=atoi(input);
               for (i=0,j=0 ; i < numservers ; i++) {
                    if (servers[i].group == k) {
                         j=1;
                    }
               }
          }
          if (j == 0) {
               stzcpy(ircptr->savedata.group,"1",50);
          }

          else if (margc != 0) {
               stzcpy(ircptr->savedata.group,input,50);
          }

          setbtv(ircbtv);
          getbtv(&savedata,usaptr->userid,0,5);
          updbtv(&ircptr->savedata);
          rstbtv();
          prfmsg(SAVDAT);
          outprf(usrnum);
          usrptr->substt=ENTRY;
          return(1);
     }
     if (ircptr->myflags&JOINED) {
          stzcpy(&ircptr->cminfo[8],spr("%s on %.15s",ircptr->nickname,ircptr->channame),30);
     }
     return(1);
}

/* name of the server is looked up */
void
gotdns(int ret,int sockfd,int hint)
{
     tempptr=(struct userinfo *)vdaoff(usrnum);

     if (sameas(ircptr->userid,usaptr->userid)) {



          if (ret != 0) {
               prf("%s error!\r",tcperror(ret));
               outprf(usrnum);
               ircptr->myflags|=DNSDONE;
               ircptr->myflags&=~DNSGOOD;
               usrptr->state=ircstate;
               usrptr->substt=ENTRY;
               if (ret != DNSFAIL &&
                   ret != DNSNONE &&
                   (ret != DNSTIMO || ircptr->servergroup > 0)) {
                    nextserver();
               }
               else {
                    setmbk(ircmsg);
                    prfmsg(IRCINT);
                    prfmsg(CHOSLG2);
                    outprf(usrnum);
                    usrptr->substt=ASKSRV;
                    rstmbk();
               }
               return;
          }
          prf("..");

          ircptr->myflags|=DNSDONE;
          ircptr->myflags|=DNSGOOD;

          ircptr->mysocket=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
          if (ircptr->mysocket < 0) {
               prf("No sockets left for IRC.\r");
               outprf(usrnum);
               usrptr->state=ircstate;
               usrptr->substt=ENTRY;
               return;
          }

          ircptr->sockinfo.s_type=AF_INET;
          ircptr->sockinfo.s_port=ircptr->serverport;
          ircptr->sockinfo.s_ip=ircptr->serverip;
          if (debug) {
               prf("\rConnecting to %s:%d [defprt: %d]\r",inet_ntoa(ircptr->serverip),ircptr->serverport,defprt);
          }
          ircptr->myflags&=~NAMESEEN;
          if (connect(ircptr->mysocket,&ircptr->sockinfo,sizeof(struct sockaddr)) == SOCKERR) {
               prf(tcperror(tcp_suberrcode));
               prf("\r");
               outprf(usrnum);
               clrprf();
               close_socket(ircptr->mysocket,CLSTMO);
               ircptr->mysocket=NOSOCK;
               usrptr->state=ircstate;
               usrptr->substt=NOSERV;
               nextserver();
               return;
          }
          setntfy(ircptr->mysocket,EVTFIRST,my_ntfy);
          tcpsethint(ircptr->mysocket,usrnum);
          outprf(usrnum);
          usrptr->state=ircstate;
          usrptr->substt=WAITCON;
     }
}

/* show the channel, ask for its users */
void
chaninfo(void)
{
     prfmsg(IRCCHA,ircptr->channame);
     if (ircptr->chantopic[0] == 0) {
          stzcpy(ircptr->chantopic,"[No Topic]",20);
     }
     prfmsg(IRCTOP,ircptr->chantopic);

     for (i=0 ; i < ircptr->numhere ; i++) {
          k=ircptr->whoop[i];
          if (i > 0) {
               prf(", ");
          }
          prf("%s%s",whocolor[k],ircptr->whoishere[i]);
          for (j=0 ; j < ircptr->numforget ; j++) {
               if (sameas(ircptr->whoishere[i],ircptr->forget[j])) {
                    prf(" (f)");
               }
          }
     }

     if (ircptr->numhere == 0) {
          prfmsg(NOHERE);
     }

     if (ircptr->numhere == 1) {
          prfmsg(ISHERE);
     }
     if (ircptr->numhere > 1) {
          prfmsg(ARHERE);
     }
     prfmsg(NAMFOT);
     outprf(usrnum);



     if (strlen(ircptr->channame) > 1) {
          stzcpy(nput,spr("NAMES %s\r\n",ircptr->channame),50);
     }

}

/* user input: CTCP commands */
int
findctcp(void)
{
     unsigned long longtime;

     if (sameto("ping ",input)) {
          stzcpy(sendbuff,spr("%s%15.15s :",ircptr->priv,input+5),100);
          longtime=hrtval();
          strcat(sendbuff,spr("\1PING %s\1\r\n",l2as(longtime)));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return(1);
     }

     if (sameto("clientinfo ",input)) {
          parsin();
          if (margc == 2) {
               stzcpy(sendbuff,spr("%s%-15.15s :",ircptr->priv,margv[1]),100);
               strcat(sendbuff,"\1CLIENTINFO\1\r\n");
          }
          else if (margc == 3) {
               stzcpy(sendbuff,spr("%s%-15.15s :",ircptr->priv,margv[1]),100);
               strcat(sendbuff,spr("\1CLIENTINFO %-.80s\1\r\n",margv[2]));
          }
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return(1);
     }

     if (sameto("time ",input) || sameto("userinfo ",input)) {
          j=5;
          if (sameto("u",input)) {
               j=9;
          }
          stzcpy(sendbuff,spr("%s%-15.15s :",ircptr->priv,input+j),100);
          if (sameto("us",input)) {
               strcat(sendbuff,"\1USERINFO\1\r\n");
          }
          else {
               strcat(sendbuff,"\1TIME\1\r\n");
          }
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return(1);
     }


     if (sameto("finger ",input) || sameto("source ",input) || sameto("version ",input)) {
          j=7;
          if (sameto("v",input)) {
               j=8;
          }
          stzcpy(sendbuff,spr("%s%-15.15s :",ircptr->priv,input+j),100);
          if (sameto("fi",input)) {
               strcat(sendbuff,"\1FINGER\1\r\n");
          }
          else if (sameto("so",input)) {
               strcat(sendbuff,"\1SOURCE\1\r\n");
          }
          else {
               strcat(sendbuff,"\1VERSION\1\r\n");
          }
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return(1);
     }

     if (sameto("version ",input)) {
          j=7;
          if (*input == '/') {
               j=3;
          }
          stzcpy(sendbuff,spr("%s%-15.15s :",ircptr->priv,input+j),100);
          strcat(sendbuff,"\1VERSION\1\r\n");
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return(1);
     }
     return(0);
}

void
cyclerou(void)                     /* status: show the list of channels */
{
     if (status != CYCLE || usrptr->state != ircstate || usrptr->substt != ONLINE) {
          dfsthn();
          return;
     }

     if (btuoba(usrnum) < OUTFULL) {
          btuinj(usrnum,CYCLE);
          return;
     }

     clrprf();
     setmbk(ircmsg);

     k=0;

     do {
          if (ircptr->listat > totpoints-1) {
               if (ircptr->myflags&SHORTLST) {
                    ircptr->myflags&=~SHORTLST;
                    prf("\r");
               }
               if (ircptr->counter == 0 && totpoints != 0) {
                    prfmsg(NOMEET);
               }

               if (totpoints == 0) {
                    prfmsg(NOCHYT);
                    if (debug && (usrptr->flags&MASTER)) {
                         prf("\r\r");
                         prf("defsrv: |%s|\r",servers[cd].name);
                         prf("nd: %d nl: %d hl: %d tn: %d tl: %d tp: %d\r\r",
                             ndlist,nlist,highlist,tempnlist,tempndlist,totpoints);
                         outprf(usrnum);
                    }
                    else {
                         ircptr->myflags|=LISTING;
                         stzcpy(nput,"LIST\r\n",10);
                         send(ircptr->mysocket,nput,strlen(nput),0);
                    }
               }
               else if (nlist == 0 && !(ircptr->myflags&LISTING)) {
                    prfmsg(MORUPD);
               }
               outprf(usrnum);
               rstmbk();
               return;
          }

          if (list2ptr[pointsptr[ircptr->listat].alpha].listnum > ircptr->listnum-1) {



               if (ircptr->listalph == 0 ||
                   ircptr->listalph == listptr[pointsptr[ircptr->listat].alpha].name[0]) {



                    i=pointsptr[ircptr->listat].alpha;
                    if (i > totlst || i < 0) {
                         pointsptr[ircptr->listat].alpha=0;
                         if (debug) shocst("IRC Error","Bogus point found");
                    }

                    if (ircptr->listsearch[0] == 0 ||
                        samein(ircptr->listsearch,
                        listptr[i].name) ||
                        (i < dscmax &&
                        samein(ircptr->listsearch,descptr[i].desc))) {
                         ircptr->counter++;
                         if ((!list2ptr[i].adult || haskey(adtkey)) &&
                             btuoba(usrnum) > OUTFULL) {

                              if (i > dscmax) {
                                   if (ircptr->myflags&SHORTLST) {
                                        prf("%-15.15s ",listptr[i].name);
                                   }
                                   else {
                                        prfmsg(CHNLST2,listptr[i].name,list2ptr[i].listnum,"");
                                   }
                              }
                              else {
                                   if (ircptr->myflags&SHORTLST) {
                                        prf("%-15.15s ",listptr[i].name);
                                   }

                                   else if (i < dscmax) {
                                        prfmsg(CHNLST2,listptr[i].name,list2ptr[i].listnum,descptr[i].desc);
                                   }


                                   else {
                                        prfmsg(CHNLST2,listptr[i].name,list2ptr[i].listnum,"");
                                   }
                              }
                         }

                         k++;
                    }
               }
          }
          ircptr->listat++;
     } while (k < 10);
     outprf(usrnum);
     btuinj(usrnum,CYCLE);
     rstmbk();

}

void
dcc_ntfy(int sockfd,word what)     /* DCC download or chat: socket event */
{
     int unum,savusr;
     int rcvd;

     clrprf();

     unum=tcpgethint(sockfd);
     if (unum < 0) {
          return;
     }

     setmbk(ircmsg);

     tempptr=(struct userinfo *)vdaoff(unum);
     savusr=usrnum;
     curusr(unum);

     switch (what) {
     case EVTCONN:
          prfmsg(DCCCON);
          outprf(usrnum);

          setntfy(sockfd,EVTTALK,dcc_ntfy);
          break;
     case EVTDATA:
     case EVTPOLL:
          if (tempptr->dccsock == sockfd && tempptr->dccfile != NULL) {
               do {
                    rcvd=recv(tempptr->dccsock,vdatmp,vdasiz,0);
                    if (rcvd > 0) {
                         if (tempptr->dccfilelen > 0) {
                              prf("\23\33[s\33[1;40H");
                              prfmsg(DCCSTT,
                                     tempptr->dccfilename,
                                     l2as(tempptr->dccfilesofar),
                                     l2as(tempptr->dccfilelen),
                                     (int)(tempptr->dccfilesofar*100/tempptr->dccfilelen));
                              prf("\33[u");
                              outprf(unum);
                         }
                         fwrite(vdatmp,rcvd,1,tempptr->dccfile);
                         tempptr->dccfilesofar+=rcvd;



                         tempdccptr=(char *)&tempptr->dccfilesofar;
                         send(tempptr->dccsock,
                              spr("%c%c%c%c",tempdccptr[3],tempdccptr[2],tempdccptr[1],tempdccptr[0]),4,0);
                    }
               } while (rcvd > 0);

               if ((long)dccmax<<10 < tempptr->dccfilesofar) {
                    prfmsg(DCCLNG);
                    outprf(usrnum);
                    rstmbk();
                    return;
               }


               freespace=dskfre(0);
               if ((long)dccfre<<20 > freespace) {




                    prfmsg(DCCDSK);
                    outprf(usrnum);
                    tempptr->dccsock=NOSOCK;
                    close_socket(sockfd,CLSTMO);
                    break;
               }
          }
          else if (tempptr->chatsock == sockfd) {
               do {
                    rcvd=recv2(tempptr->chatsock,vdatmp,RCVSIZ,MSG_LINE);
                    if (rcvd > 0) {
                         prfmsg(DCCWHI,tempptr->chatnick,vdatmp);
                         outprf(usrnum);
                    }
               } while (rcvd > 0);
          }

          break;
     case EVTCLOSE:
          if (tempptr->dccsock == sockfd && tempptr->dccsock != NOSOCK) {
               tcpsethint(tempptr->dccsock,-1);
               close_socket(tempptr->dccsock,CLSTMO);
               tempptr->dccsock=NOSOCK;
               if (tempptr->dccfile != NULL) {
                    fclose(tempptr->dccfile);
               }
               tempptr->dccfile=NULL;
               tempptr->myflags&=~DCCXFR;



               if (!ftgnew()) {
                    prfmsg(DCCNEF);
               }
               else if (tempptr->dccfilesofar != tempptr->dccfilelen &&
                        tempptr->dccfilelen != 0) {
                    prfmsg(DCCCOR,l2as(tempptr->dccfilelen),l2as(tempptr->dccfilesofar));
               }
               else {
                    stzcpy(ftgptr->tagspc,tempptr->dccfilename,FILSIZ);
                    ftgptr->tshndl=dcchdnl;
                    ftgptr->flags=0;
                    ftgsbm("?");
                    outprf(usrnum);
               }
          }

          else if (tempptr->chatsock == sockfd && tempptr->chatsock != NOSOCK) {
               tcpsethint(tempptr->chatsock,-1);
               close_socket(tempptr->chatsock,CLSTMO);
               tempptr->chatsock=NOSOCK;
               prfmsg(CHACLO);
               outprf(usrnum);
               tempptr->myflags&=~DCCCHT;
               break;
          }
          break;
     case EVTGONE:
          if (tempptr->dccsock == sockfd && tempptr->dccsock != NOSOCK) {
               close_socket(tempptr->dccsock,CLSTMO);
               tempptr->dccsock=NOSOCK;
               if (tempptr->dccfile != NULL) {
                    fclose(tempptr->dccfile);
               }
               tempptr->dccfile=NULL;
               tempptr->myflags&=~DCCXFR;
          }
          if (tempptr->chatsock == sockfd && tempptr->chatsock != NOSOCK) {
               close_socket(tempptr->chatsock,CLSTMO);
               tempptr->chatsock=NOSOCK;
               tempptr->myflags&=~DCCCHT;
          }
          break;
     }
     curusr(savusr);
     usrnum=savusr;
     rstmbk();

}

void
dccul_ntfy(int sockfd,word what)   /* DCC upload: socket event */
{
     int rcvd,itmp,newsockfd,savusr,unum;
     struct sockaddr sa;

     clrprf();

     unum=tcpgethint(sockfd);
     if (unum < 0) {
          return;
     }
     tempptr=(struct userinfo *)vdaoff(unum);
     savusr=usrnum;
     curusr(unum);

     switch (what) {
     case EVTCONN:
          setmbk(ircmsg);
          prfmsg(DCCULCON);
          outprf(usrnum);
          rstmbk();

          setntfy(sockfd,EVTSEND,dccul_ntfy);
          dcculsendsome(sockfd);
          break;
     case EVTCLOSE:
     case EVTGONE:
          if (tempptr->dccsock > 0) {
               closedccul(sockfd);
          }
          break;
     case EVTDATA:
     case EVTPOLL:
          do {
               rcvd=recv(sockfd,vdatmp,RCVSIZ,0);
               if (rcvd > 0) {
                    tempdccptr=(char *)&tempdcclong;
                    tempdccptr[3]=vdatmp[0]; tempdccptr[2]=vdatmp[1];
                    tempdccptr[1]=vdatmp[2]; tempdccptr[0]=vdatmp[3];

                    if (tempptr->dccullen == tempdcclong) {
                         if (debug) shocst("TCPIRC DCC SEND","End of file acknowledged.Closing.");
                         closedccul(sockfd);
                         rcvd=0;
                    }
                    else {
                         dcculsendsome(sockfd);
                    }
               }
          } while (rcvd > 0);
          break;

     case EVTACCP:
          itmp=sizeof(struct sockaddr);
          newsockfd=accept(sockfd,&sa,&itmp);
          if (newsockfd == SOCKERR) {
               shocst("TCPIRC DCC SEND","Can't accept. err: %d",tcp_errcode);
          }
          else {
               setntfy(newsockfd,EVTSERVE,dccul_ntfy);
               tcpsethint(newsockfd,usrnum);
          }
          close_socket(sockfd,1);
          break;
     }
     usrnum=savusr;
     curusr(savusr);

}

void
dcculsendsome(int sockfd)          /* DCC upload: send the next block */
{
     int len2send;

     tempptr->dccfile=fopen(spr("TCPIRC\\DCCUP%d",usrnum),"rb");

     if (tempptr->dccfile == NULL) {
          shocst("TCPIRC DCC SEND:","File Disappeared");
          closedccul(sockfd);
          return;
     }
     fseek(tempptr->dccfile,tempptr->dcculfsf,SEEK_SET);
     len2send=RCVSIZ;
     if (fread(vdatmp,RCVSIZ,1,tempptr->dccfile) != 1) {
          len2send=tempptr->dccullen-tempptr->dcculfsf;
     }

     if (debug) shocst("TCPIRC DCC SEND:","Sending %d bytes",len2send);
     send(sockfd,vdatmp,len2send,0);
     tempptr->dcculfsf+=len2send;
     fclose(tempptr->dccfile);

}

/* DCC upload: end */
void
closedccul(int sockfd)
{
     tempptr->dccsock=NOSOCK;
     tempptr->myflags&=~DCCXFR;
     tempptr->dcculfsf=0;
     tempptr->dcculport=-1;
     close_socket(sockfd,1);

}


/* IRC server: socket event */
void
my_ntfy(int sockfd,word what)
{
     int unum,savusr;
     int rcvd;

     clrprf();
     setmbk(ircmsg);

     unum=tcpgethint(sockfd);
     if (unum < 0) {
          rstmbk();
          return;
     }
     savusr=usrnum;
     curusr(unum);

     if (ircptr->mysocket != sockfd) {
          rstmbk();
          return;
     }

     switch (what) {
     case EVTCONN:
          if (ircptr->mysocket != sockfd) {
               rstmbk();
               return;
          }
          prfmsg(IRCCO2);
          outprf(usrnum);
          setntfy(ircptr->mysocket,EVTTALK,my_ntfy);

          stzcpy(sendbuff,spr("USER %s %s ",ircptr->email,domainname),100);
          strcat(sendbuff,spr("unknown :%.30s\r\n",ircptr->userid));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          send(ircptr->mysocket,spr("NICK %.10s\r\n",ircptr->nickname),strlen(ircptr->nickname)+7,0);

          ircptr->myflags|=TOJOIN;
          usrptr->state=ircstate;
          usrptr->substt=ONLINE;

          start_surcharge(usrnum,ircptr);

          break;
     case EVTDATA:
     case EVTPOLL:
          do {
               setmem(vdatmp,RCVSIZ,0);
               rcvd=recv2(ircptr->mysocket,vdatmp,RCVSIZ,MSG_LINE);
               if (rcvd > 0) {
                    ircptr->bytes+=rcvd;
                    if (debug2) {
                         prf("%s\r",vdatmp);
                         outprf(unum);
                    }
                    printmsg(vdatmp);
               }
          } while (rcvd > 0);

          prf("\33[0;1;37m");
          outprf(usrnum);
          break;

     case EVTCLOSE:
     case EVTGONE:
          end_surcharge(usrnum,ircptr);

          if (debug && what == EVTCLOSE)
               shocst("IRC Client hit Close Stage 1","");
          if (debug && what == EVTGONE) {
               shocst("IRC Client hit Close Stage 2","");
          }
          if (usrnum >= 0 && usrnum < nterms) {
               isondefault[usrnum]=0;
          }
          if (ircptr->myflags&CLOSING) {
               ircptr->myflags&=~CLOSING;
               ircptr->mysocket=NOSOCK;
          }


          else if (ircptr->mysocket != NOSOCK) {
               tcpsethint(ircptr->mysocket,-1);
               close_socket(ircptr->mysocket,CLSTMO);
               ircptr->mysocket=NOSOCK;
               usrptr->state=ircstate;
               usrptr->substt=LOSTCON;
               if (!(ircptr->myflags&ACTIVE)) {
                    nextserver();
                    prfmsg(NIYCL2);
               }
               else {
                    prfmsg(FINCL2);
               }
               outprf(usrnum);
               break;
          }
          break;
     }
     curusr(savusr);
     usrnum=savusr;
     rstmbk();

}



/* handle a line from the IRC server */
void EXPORT
printmsg(char *where)
{
     int temp;

     if (ircptr->mysocket != NOSOCK) {



          if (!(ircptr->myflags&NAMESEEN) && where[0] == ':') {
               check_dualdefault(ircptr->servername,where+1);
               ircptr->myflags|=NAMESEEN;
          }

          if (usrptr->state != ircstate) {
               if (sameto("PING ",where)) {
                    pong(ircptr->mysocket,where+5);
               }
               return;
          }

          setmbk(ircmsg);

          if (*where == ':') {

               if (sameto(ircptr->servername,where+1)) {
                    procfromserver(where);
               }



               else {
                    getnickname(where);
                    textstart=skpwrd(where+(strlen(fromwhom)+1))+1;
                    parse(textstart,1);

                    for (i=0 ; i < ircptr->numforget ; i++) {
                         if (sameas(fromwhom,ircptr->forget[i])) {
                              if (sameto("NICK",textstart)) {

                                   stzcpy(ircptr->forget[i],words[1],NIKSIZ);
                                   rstmbk();
                                   return;
                              }
                              if (sameto("PRIVMSG",textstart) && sameas(words[1],ircptr->nickname)) {

                                   stzcpy(sendbuff,spr("%s%s :",ircptr->notice,fromwhom),100);
                                   strcat(sendbuff,spr("Sorry, %s has forgotten you!\r\n",ircptr->nickname));
                                   send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
                              }
                              rstmbk();
                              return;
                         }
                    }



                    i=0;

                    if (sameas(words[0],"PRIVMSG") || sameas(words[0],"NOTICE")) {
                         if (!(ircptr->myflags&JOINED)) {
                              rstmbk();
                              return;
                         }
                         if (numwords > 1) {

                              if (sameas(words[1],ircptr->nickname)) {
                                   if (ircptr->myflags&ISCTCP) {
                                        if (sameas(words[0],"NOTICE")) {
                                             ircptr->myflags|=ISNOTE;
                                        }
                                        doctcp();
                                   }
                                   else {
                                        prfmsg(IRCWHS,fromwhom,words[2]);
                                   }
                                   i=1;
                              }


                              else if (ircptr->myflags&ISCTCP) {
                                   prfmsg(IRCACT,fromwhom,ircptr->actionstart);
                                   i=1;
                              }

                              else {
                                   stzcpy(ircptr->whoishere[ircptr->numhere],ircptr->nickname,NIKSIZ);






                                   for (i=0 ; i < ircptr->numhere+1 ; i++) {
                                        if (sameto(ircptr->whoishere[i],words[2])) {
                                             tmpptr=words[2];
                                             tmpptr+=strlen(ircptr->whoishere[i]);
                                             if (*tmpptr == ':') {
                                                  if (ircptr->numhere == i) {

                                                       prfmsg(DIRYOU,fromwhom,words[2] +strlen(ircptr->nickname) +1);
                                                  }

                                                  else {
                                                       prfmsg(DIROTH,fromwhom,ircptr->whoishere[i],words[2] +strlen(ircptr->whoishere[i]) +1);
                                                  }
                                                  i=temp=1000;
                                             }
                                        }
                                   }

                                   if (temp != 1000) {


                                        prfmsg(IRCPUB,fromwhom,words[2]);
                                        i=1;
                                   }
                              }
                         }
                    }


                    if (!sameas(fromwhom,ircptr->nickname)) {
                         k=0;
                         if (sameto("JOIN",textstart)) {
                              prfmsg(MSJOIN,fromwhom);
                              stzcpy(ircptr->whoishere[ircptr->numhere],fromwhom,NIKSIZ);
                              ircptr->whoop[ircptr->numhere]=0;
                              ircptr->numhere++;
                              if (ircptr->numhere > MAXUSR-1) {
                                   ircptr->numhere=MAXUSR-1;
                              }
                              i=1;
                         }
                         if (sameto("PART",textstart)) {
                              prfmsg(MSPART,fromwhom);
                              k=1;
                              i=1;
                         }
                         if (sameto("QUIT",textstart)) {
                              if (sameas(fromwhom,words[1])) {
                                   prfmsg(MSQNOM,fromwhom);
                              }
                              else {
                                   prfmsg(MSQUIT,fromwhom,words[1]);
                              }
                              k=1;
                              i=1;
                         }
                         if (sameto("NICK",textstart)) {
                              prfmsg(OTHNEW,fromwhom,words[1]);
                              for (i=0 ; i < ircptr->numhere ; i++) {
                                   if (sameas(fromwhom,ircptr->whoishere[i])) {
                                        stzcpy(ircptr->whoishere[i],words[1],NIKSIZ);
                                   }
                              }
                              i=1;
                         }
                         if (sameto("TOPIC",textstart)) {
                              prfmsg(NEWTOP,words[1],words[2]);
                              stzcpy(ircptr->chantopic,words[2],TOPSIZ);
                              i=1;
                         }
                         if (sameto("INVITE",textstart)) {
                              prfmsg(MSINVT,fromwhom,words[2]);
                              i=1;
                         }
                         if (sameto("MODE",textstart)) {
                              if (strlen(ircptr->channame) > 1) {
                                   stzcpy(nput,spr("NAMES %s\r\n",ircptr->channame),50);
                                   send(ircptr->mysocket,nput,strlen(nput),0);
                              }

                              prfmsg(MODCHN,fromwhom,words[2],words[3],words[1],words[4]);
                              i=1;
                         }

                         if (sameto("KICK",textstart)) {
                              if (sameas(ircptr->nickname,words[2])) {
                                   prfmsg(MSKICK,fromwhom,"YOU",words[1],words[3]);
                                   stzcpy(ircptr->channame,"",1);
                              }
                              else {
                                   prfmsg(MSKICK,fromwhom,words[2],words[1],words[3]);
                              }
                              k=1;
                              i=1;
                              stzcpy(fromwhom,words[2],NIKSIZ);
                         }
                         if (k == 1) {
                              kickuser(fromwhom);
                              i=1;
                         }
                    }

                    else {
                         i=1;
                    }

                    if (i == 0) {
                         prf("\33[0;1;31m%s: \33[0;1;37m%s\r",fromwhom,textstart);
                    }
               }
          }

          else if (sameto("PING",where)) {
               pong(ircptr->mysocket,where+5);
          }
          else {
               if ((ircptr->myflags&ACTIVE) &&
                   (ircptr->myflags&JOINED) && strlen(where) > 0) {

                    prf("\33[37mNotice: %s\r",where);
               }
               if (sameto("ERROR",where) && !(ircptr->myflags&JOINED) &&
                   !(ircptr->myflags&QUITING)) {
                    prf("\r%s\r",where+6);
               }
          }

          rstmbk();
     }
}

void
kickuser(char *where)              /* a user has left the channel */
{
     int i;

     for (i=0 ; i < ircptr->numhere ; i++) {
          if (sameas(where,ircptr->whoishere[i])) {
               ircptr->numhere--;
               if (ircptr->numhere < 0) {
                    ircptr->numhere=0;
               }
               ircptr->whoop[i]=ircptr->whoop[ircptr->numhere];
               stzcpy(ircptr->whoishere[i],ircptr->whoishere[ircptr->numhere],NIKSIZ);
          }
     }
     return;
}







/* handle a CTCP message */
void
doctcp(void)
{
     int notice;
     unsigned long longtime,longtime2,longtime3;

     notice=ircptr->myflags&ISNOTE;
     ircptr->myflags&=~ISNOTE;

     parse(words[2]+1,1);

     if (sameas(words[0],"DCC") && sameas(words[1],"SEND")) {
          if (atol(words[5]) > (long)dccmax<<10) {
               prfmsg(DCCLNG);
               return;
          }
          if (ircptr->myflags&DCCXFR) {
               prfmsg(NEWDCC,fromwhom);
               return;
          }
          stzcpy(ircptr->dccfilename,words[2],FILSIZ);
          ircptr->dccip=atol(words[3]);
          ircptr->dccport=atoi(words[4]);
          ircptr->dccfilelen=atol(words[5]);
          ircptr->dccticker=ticker;
          prfmsg(TYPDCC,ircptr->dccfilename,l2as(ircptr->dccfilelen),fromwhom);
          return;
     }
     if (sameas(words[0],"DCC") && sameas(words[1],"CHAT")) {
          if (ircptr->myflags&DCCCHT) {
               prfmsg(NEWCHT,fromwhom);
               return;
          }
          ircptr->chatip=atol(words[3]);
          ircptr->chatport=atoi(words[4]);
          stzcpy(ircptr->chatnick,fromwhom,NIKSIZ);
          ircptr->chatticker=ticker;
          prfmsg(TYPCHT,fromwhom);
          return;
     }

     if (sameas(words[0],"FINGER")) {
          if (numwords > 1) {
               prfmsg(FININF,fromwhom);
               if (numwords > 1) {
                    for (i=1 ; i < numwords ; i++) {
                         prf(" %s",words[i]);
                    }
               }
               prf("\r");
               return;
          }

          prfmsg(FINREQ,fromwhom);
          stzcpy(sendbuff,spr("%s%s :\1FINGER :",ircptr->notice,fromwhom),100);
          strcat(sendbuff,spr("Real Name: %s.  Idle: %u seconds.\1\r\n",ircptr->userid,ticker-ircptr->idletick));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return;
     }


     if (sameas(words[0],"VERSION")) {
          if (numwords > 1) {
               prfmsg(VERINF,fromwhom);
               if (numwords > 1) {
                    for (i=1 ; i < numwords ; i++) {
                         prf(" %s",words[i]);
                    }
               }
               prf("\r");
               return;
          }

          prfmsg(VERREQ,fromwhom);
          stzcpy(sendbuff,spr("%s%s :\1VERSION :",ircptr->notice,fromwhom),100);
          strcat(sendbuff,spr("Major TCP/IP IRC Client:1.10:MS-DOS MBBS/WG\1\r\n"));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return;
     }


     if (sameas(words[0],"SOURCE")) {
          if (numwords > 1) {
               prfmsg(SRCINF,fromwhom);
               if (numwords > 1) {
                    for (i=1 ; i < numwords ; i++) {
                         prf(" %s",words[i]);
                    }
               }
               prf("\r");
               return;
          }

          prfmsg(SRCREQ,fromwhom);
          stzcpy(sendbuff,spr("%s%s :\1SOURCE :",ircptr->notice,fromwhom),100);
          strcat(sendbuff,spr("gm.gamemaster.qc.ca\1\r\n"));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return;
     }


     if (sameas(words[0],"USERINFO")) {
          if (numwords > 1) {
               prfmsg(USRINF,fromwhom);
               if (numwords > 1) {
                    for (i=1 ; i < numwords ; i++) {
                         prf(" %s",words[i]);
                    }
               }
               prf("\r");
               return;
          }

          prfmsg(USRREQ,fromwhom);
          stzcpy(sendbuff,spr("%s%s :\1USERINFO :",ircptr->notice,fromwhom),100);
          strcat(sendbuff,ircptr->userinfo);
          strcat(sendbuff,spr("\1\r\n"));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return;
     }


     if (sameas(words[0],"CLIENTINFO")) {
          if (numwords > 1) {
               prfmsg(CLIINF,fromwhom);
               if (numwords > 1) {
                    for (i=1 ; i < numwords ; i++) {
                         prf(" %s",words[i]);
                    }
               }
               prf("\r");
               return;
          }

          prfmsg(CLIREQ,fromwhom);
          stzcpy(sendbuff,spr("%s%s :\1CLIENTINFO :",ircptr->notice,fromwhom),100);
          strcat(sendbuff,"I know: ACTION FINGER VERSION SOURCE USERINFO CLIENTINFO PING TIME ERRMSG\1\r\n");
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return;
     }



     if (sameas(words[0],"PING")) {
          if (!notice) {

               prfmsg(PININF,fromwhom);
               if (numwords > 1) {
                    for (i=1 ; i < numwords ; i++) {
                         prf(" %s",words[i]);
                    }
               }
               prf("\r");

               stzcpy(sendbuff,spr("%s%s :",ircptr->notice,fromwhom),100);
               strcat(sendbuff,spr("\1PING %.80s\1\r\n",words[1]));
               send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          }
          else {
               longtime=atol(words[1]);
               longtime2=hrtval();
               longtime3=(longtime2-longtime)/655L;
               i=longtime3/100L;
               j=longtime3-i*100L;
               prfmsg(PINRET,i,j);
          }
          return;
     }

     if (sameas(words[0],"TIME")) {
          if (numwords > 1) {
               prfmsg(TIMINF,fromwhom);
               if (numwords > 1) {
                    for (i=1 ; i < numwords ; i++) {
                         prf(" %s",words[i]);
                    }
               }
               prf("\r");
               return;
          }

          prfmsg(TIMREQ,fromwhom);
          stzcpy(sendbuff,spr("%s%s :\1TIME :",ircptr->notice,fromwhom),100);
          strcat(sendbuff,spr("%s %s\1\r\n",nctime(now()),ncdate(today())));
          send(ircptr->mysocket,sendbuff,strlen(sendbuff),0);
          return;
     }


     if (sameas(words[0],"ERRMSG")) {
          prfmsg(CTCPER,fromwhom);
          if (numwords > 1) {
               for (i=1 ; i < numwords ; i++) {
                    prf(" %s",words[i]);
               }
          }
          prf("\r");
     }


}












/* handle a message of the server */
void
procfromserver(char *samewhere)
{
     int command;
     int temp;
     int temp2;




     temp=strlen(ircptr->servername)+2;
     if (samewhere == NULL || strlen(samewhere) < temp) {
          return;
     }
     parse(samewhere+temp,1);

     textstart=words[2];
     command=atoi(words[0]);

     prfit=0;
     switch (command) {
     case 1:
     case 2:
     case 3:
     case 4:
          init_join(ircptr);
          prfit=1;
          break;
     case 251:
     case 252:
     case 253:
     case 254:
     case 255:
     case 256:
     case 257:
     case 258:
     case 259:
          if (motddsp && ircptr->flushing == 0)
               prfit=1;
          else {
               prfit=0;
          }
          break;
     case 372:
     case 375:
     case 376:
          if (((ircptr->myflags&ACTIVE) || motddsp) && ircptr->flushing == 0) {
               prfit=1;
          } else prfit=0;
          if (command == 376) {
               ircptr->flushing=0;
          }
          break;
     case 301:
          if (numwords > 2) {
               prfmsg(WHOAWY,words[2],words[3]);
               outprf(usrnum);
          }
          break;
     case 311:
          if (numwords > 5) {
               prfmsg(WHONIK,words[2],words[6],words[3],words[4]);
               outprf(usrnum);
          }
          else prfit=1;
          break;
     case 312:
          if (numwords > 3) {
               prfmsg(WHOSRV,words[2],words[3],words[4]);
               outprf(usrnum);
          } else prfit=1;
          break;
     case 313:
          if (numwords > 1) {
               prfmsg(WHOOPR,words[2]);
               outprf(usrnum);
          } else prfit=1;
          break;

     case 317:
          if (numwords > 3) {
               prfmsg(WHOIDL,words[2],words[3]);
               outprf(usrnum);
          } else prfit=1;
          break;
     case 318:
     case 366:
          break;
     case 319:
          if (numwords > 2) {
               prfmsg(WHOWHO,words[2],words[3]);
               outprf(usrnum);
          } else prfit=1;
          break;
     case 321:
          if (ircptr->myflags&LISTING) {
               ircptr->emptychan=1;
          }
          break;



     case 323:
          if (ircptr->emptychan) {
               prfmsg(EMPTYC);
               outprf(usrnum);
          }

          if (ircptr->myflags&LISTING) {
               ircptr->myflags&=~LISTING;
          }
          ircptr->flushing=0;
















          break;

     case 322:
          if ((ircptr->myflags&LISTING) && ircptr->flushing == 0) {
               if (numwords > 3 && atoi(words[3]) > ircptr->listnum-1 &&
                   btuoba(usrnum) > OUTFULL) {



                    prfmsg(CHNLST2,words[2]+1,atoi(words[3]),words[4]);
                    outprf(usrnum);
               }
          }


          if (ircptr->servergroup == DEFGROUP && ircptr->servernum == 0) {
               for (i=0 ; i < fchunk ; i++) {
                    if (prelastchunk+i < nlist && sameas(words[2],listptr[prelastchunk+i].name)) {
                         stzcpy(descptr[prelastchunk+i].desc,words[4],DSCSIZ);
                         list2ptr[prelastchunk+i].listnum=atoi(words[3]);
                    }
               }
          }
          ircptr->emptychan=0;
          break;
     case 331:
          if (!(ircptr->myflags&JOINED)) {
               prf("\r\r");
               ircptr->myflags|=JOINED;
          }
          prfmsg(CHNNAM,words[2]);
          prfmsg(CHNTOP,"[No Topic Defined]");
          outprf(usrnum);
          stzcpy(ircptr->chantopic,"[No Topic Defined]",TOPSIZ);
          break;
     case 332:
          if (!(ircptr->myflags&JOINED)) {
               prf("\r\r");
               ircptr->myflags|=JOINED;
          }
          prfmsg(CHNNAM,words[2]);
          prfmsg(CHNTOP,words[3]);
          outprf(usrnum);
          stzcpy(ircptr->chantopic,words[3],TOPSIZ);
          break;
     case 353:
          if (!(ircptr->myflags&JOINED)) {
               ircptr->myflags|=JOINED;
               if (ircptr->servergroup == DEFGROUP) {
                    if (debug) shocst("TCPIRC: User on default","");
                    isondefault[usrnum]=1;
               }

               else if (debug) {
                    shocst("TCPIRC: User not on default","");
                    shocst("TCPIRC:","|%s|%s|",servers[cd].name,ircptr->servername);
               }

               prf("\r\r");
               outprf(usrnum);
          }
          i=3;

          if (sameas(words[2],"=") && numwords > 3) {
               i=4;
          }
          if (sameas(words[2],"@") && numwords > 3) {
               i=4;
          }

          if (sameas(words[2],"*") && numwords > 3) {
               i=4;
          }

          if (sameas(words[i-1],ircptr->channame)) {
               temp=1;
               temp2=1;
          }
          else {
               temp=0;
               temp2=0;
          }
          if (ircptr->myflags&NEWNAMS) {
               ircptr->myflags&=~NEWNAMS;
               temp=0;
          }
          if (temp2) {
               ircptr->numhere=0;
          }

          parse(words[i],1);

          j=2;
          if (!temp2) {
               j=1;
          }

          if (numwords < j) {
               break;
          }

          for (i=0,j=0 ; i < numwords ; i++) {
               if (*words[i] == '@') {
                    k=1;
                    if (temp2) {
                         ircptr->whoop[ircptr->numhere]=1;
                    }
               }
               else {
                    k=0;
                    if (temp2) {
                         ircptr->whoop[ircptr->numhere]=0;
                    }
               }

               if (!temp && !sameas(words[i]+k,ircptr->nickname)) {
                    if (j > 0) {
                         prf(", %s%s",whocolor[k],words[i]+k);
                    }
                    else {
                         prf("%s%s",whocolor[k],words[i]+k);
                    }
               }
               if (sameas(words[i]+k,ircptr->nickname)) {
                    j--;
               }
               if (temp2) {
                    if (!sameas(words[i]+k,ircptr->nickname)) {
                         stzcpy(ircptr->whoishere[ircptr->numhere],words[i]+k,NIKSIZ);
                         ircptr->numhere++;
                         if (ircptr->numhere > MAXUSR-1) {
                              ircptr->numhere=MAXUSR-1;
                         }
                    }
               }
               j++;
          }
          if (!temp) {
               if (j < 2) {
                    if (temp2) {
                         prfmsg(ISHERE);
                         outprf(usrnum);
                    }
                    else {
                         prfmsg(ITHERE);
                         outprf(usrnum);
                    }
               }
               else {
                    if (temp2) {
                         prfmsg(ARHERE);
                         outprf(usrnum);
                    }
                    else {
                         prfmsg(ITHERE);
                         outprf(usrnum);
                    }
               }
          }
          break;



     case 401:
          prfmsg(NOONEN,words[2]);
          break;
     case 433:
          if (!(ircptr->myflags&JOINED)) {
               prfmsg(REPEAT2);
               usrptr->substt=NEWNICK;
               return;
          }
          else {
               prfmsg(BADNICK,ircptr->oldnick);
               newnickname(ircptr->oldnick);
               send(ircptr->mysocket,spr("NICK %s\r\n",ircptr->nickname),strlen(ircptr->nickname)+7,0);
          }
          break;
     case 471:
     case 473:
     case 474:
     case 475:
          if (!(ircptr->myflags&JOINED)) {
               ircptr->myflags|=JOINED;
               stzcpy(ircptr->channame,"",CHNSIZ);
               if (ircptr->servergroup == DEFGROUP) {
                    if (debug) shocst("TCPIRC: User on default","");
                    isondefault[usrnum]=1;
               }

               else if (debug) {
                    shocst("TCPIRC: User not on default","");
                    shocst("TCPIRC:","|%s|%s|",servers[cd].name,ircptr->servername);
               }

               prfmsg(BADDEF,ircptr->defaultchan);
          }
          else {
               prfmsg(BADCHN,words[1]);
               stzcpy(ircptr->channame,"",CHNSIZ);
          }
          break;

     default:
          prfit=1;
     }

     if (prfit == 1) {
          for (i=1,j=0 ; i < numwords ; i++) {
               if (samein("names",words[i-1]) && samein("unknown",words[i])) {
                    j=1;
               }
          }
          if (j == 1) {
               return;
          }

          j=0;
          prf("*** ");
          for (i=2 ; i < numwords ; i++) {
               prf("%s ",words[i]);
               if (samein("operator",words[i])) j++;
               if (samein("not",words[i])) j++;
          }
          prf("\r");
          if (j > 1 && strlen(ircptr->channame) > 1) {
               stzcpy(nput,spr("TOPIC %s\r\n",ircptr->channame),50);
               send(ircptr->mysocket,nput,strlen(nput),0);
          }
     }

     if (!(ircptr->myflags&JOINED)) {
          prf("\33[0;1;37m.");
          outprf(usrnum);
     }

}


















/* put a channel into the new list */
void
proclist(void)
{
     if (sameas(words[2],"*")) {
          return;
     }

     if (strlen(words[2]) > CHNSIZ-1) {
          return;
     }


     for (i=0 ; strlen(words[2]) > i ; i++) {
          if (words[2][i] < ' ') {
               return;
          }
          if (words[2][i] > 175) {
               return;
          }
     }

     if (flags&LSTBUSY) {
          if (numwords > 3) {
               if (atoi(words[3]) > lstmin) {
                    if (*words[2] == '#') {
                         stzcpy(listptr[tempnlist].name,words[2]+1,CHNSIZ);
                    }
                    else {
                         stzcpy(listptr[tempnlist].name,words[2],CHNSIZ);
                    }
                    if (tempnlist > dscmax) {
                         shocst("IRC LIST Error!","TEMPNLIST is %d!",tempnlist);
                    }
                    list2ptr[tempnlist].listnum=atoi(words[3]);
                    stzcpy(descptr[tempnlist].desc,words[4],DSCSIZ);

                    list2ptr[tempnlist].adult=0;
                    for (i=0 ; i < numbadwords ; i++) {
                         if (samein(badwords[i],words[2])) list2ptr[tempnlist].adult=1;
                         if (samein(badwords[i],words[4])) list2ptr[tempnlist].adult=1;
                    }
                    tempnlist++;
                    if (tempnlist > dscmax-1) tempnlist--;
               }
               else {
                    if (*words[2] == '#') {
                         stzcpy(listptr[tempndlist].name,words[2]+1,CHNSIZ);
                    }
                    else {
                         stzcpy(listptr[tempndlist].name,words[2],CHNSIZ);
                    }
                    list2ptr[tempndlist].listnum=atoi(words[3]);

                    list2ptr[tempndlist].adult=0;
                    for (i=0 ; i < numbadwords ; i++) {
                         if (samein(badwords[i],words[2])) list2ptr[tempndlist].adult=1;
                         if (samein(badwords[i],words[4])) list2ptr[tempndlist].adult=1;
                    }
                    tempndlist++;
                    if (tempndlist > totlst-1) tempndlist--;
               }



               temptotpoints++;

               if (temptotpoints > totlst) {
                    shocst("IRC LIST Error!","TEMPTOTPOINTS=%d",temptotpoints);
               }

               if (temptotpoints == 1) {
                    if (tempnlist != 0) pointsptr[0].tempalpha=0;
                    else pointsptr[0].tempalpha=dscmax;
               }
               else {
                    k=1;
                    if (atoi(words[3]) > lstmin) {
                         if (tempnlist >= dscmax-2) {
                              k=0;
                              temptotpoints--;
                         }
                    }
                    if (k != 0 && tempndlist >= totlst-2) {
                         k=0;
                         temptotpoints--;
                    }
                    if (k != 0) {
                         k=temptotpoints-1;

                         binsortptr=(temptotpoints-1)/2;
                         lowestposs=0;
                         highestposs=temptotpoints-1;
                         j=15;
                         do {
                              i=stricmp(words[2]+1,listptr[pointsptr[binsortptr].tempalpha].name);
                              if (i < 0) {
                                   highestposs=binsortptr-1;
                                   binsortptr=(binsortptr+lowestposs)/2;
                              }
                              if (i > 0) {
                                   lowestposs=binsortptr+1;
                                   binsortptr=(binsortptr+highestposs)/2;
                              }


                              j--;
                         } while (j != 0);

                         k=binsortptr+1;




                         for (j=temptotpoints-1 ; j > k ; j--) {
                              pointsptr[j].tempalpha=pointsptr[j-1].tempalpha;
                         }
                         if (atoi(words[3]) > lstmin) {
                              pointsptr[k].tempalpha=tempnlist-1;
                         }
                         else {
                              pointsptr[k].tempalpha=tempndlist-1;
                         }
                         if (k > totlst || j > totlst) shocst("TCPIRC LIST Error!","j=%d k=%d",j,k);
                    }
               }
          }


          temphighlist++;
     }

}



/* tagspec handler of DCC downloads */
int
dcchdnl(int tshcod)
{

     int rc=0;

     setmbk(ircmsg);

     switch (tshcod) {
     case TSHDSC:
          sprintf(tshmsg,"DCC file %s",ircptr->dccfilename);
          break;
     case TSHVIS:
          rc=1;
          break;
     case TSHBEG:
          sprintf(tshmsg,"TCPIRC\\%s",spr("TCPIR%d.FIL",usrnum));
          strcpy(ftfscb->fname,ircptr->dccfilename);
          rc=1;
          break;
     case TSHEND:
          unlink(spr("TCPIRC\\TCPIR%d.FIL",usrnum));
          break;
     case TSHSKP:
          unlink(spr("TCPIRC\\TCPIR%d.FIL",usrnum));
          break;
     case TSHFIN:
          usrptr->state=ircstate;
          usrptr->substt=ONLINE;
          prfmsg(DCCCOM);
          rc=1;
          break;
     case TSHHUP:
          lostcarr();
          break;
     }
     rstmbk();
     return(rc);
}

int
dccupload(int fupcod)              /* upload handler of files for DCCSEND */
{

     int rc=0;

     switch (fupcod) {
     case FUPBEG:
          ftfscb->maxbyt=(long)dccmax<<10;
          if (access(spr("TCPIRC\\DCCUP%d",usrnum),0) == 0) {
               unlink(spr("TCPIRC\\DCCUP%d",usrnum));
               ircptr->dccullen=0;
          }
          sprintf(ftfbuf,"TCPIRC\\DCCUP%d",usrnum);
          rc=1;
          break;
     case FUPEND:
          ircptr->dccullen=ftfscb->actbyt;
          sprintf(ftfbuf,"TCPIRC\\DCCUP%d",usrnum);
          break;
     case FUPSKP:
          ircptr->dccullen=0;
          unlink(spr("TCPIRC\\DCCUP%d",usrnum));
          break;
     case FUPFIN:
          usrptr->state=ircstate;
          usrptr->substt=ONLINE;
          setmbk(ircmsg);
          prfmsg(DCCULDUN);
          rstmbk();
          rc=1;
     }
     return(rc);
}












/* split a line into its parameters */
void EXPORT
parse(char *startptr,int recaction)
{
     char *tempsptr,*temptoptr;







     int hitcolon=0;
     int displayflags=0;
     temptoptr=tempbuff;
     if (recaction) {
          ircptr->myflags&=~ISCTCP;
     }

     if (*startptr == 0) {
          numwords=0;
          for (i=0 ; i < MINPRM ; i++) {
               words[i]=startptr;
          }
          return;
     }

     tempsptr=startptr;

     numwords=1;
     words[0]=temptoptr;

     do {
          if (*tempsptr == 1) {
               if (recaction && !(ircptr->myflags&ISCTCP)) {
                    ircptr->myflags|=ISCTCP;
                    ircptr->actionstart=skpwrd(tempsptr+1)+1;
                    *tempsptr=178;
               }
               else {
                    *tempsptr=0;
               }
          }

          if (*tempsptr == 2) {
               displayflags^=1;
               if (displayflags&1) {
                    stzcpy(temptoptr,"\33[7m",10);
                    temptoptr+=3;
               }
               else {
                    stzcpy(temptoptr,"\33[0m",10);
                    temptoptr+=3;
               }
               *tempsptr='m';
          }

          if (*tempsptr == 22) {
               displayflags^=4;
               if (displayflags&4) {
                    stzcpy(temptoptr,"\33[4m",10);
                    temptoptr+=3;
               }
               else {
                    stzcpy(temptoptr,"\33[0m",10);
                    temptoptr+=3;
               }
               *tempsptr='m';
          }

          if (*tempsptr == 31) {
               displayflags^=2;
               if (displayflags&2) {
                    stzcpy(temptoptr,"\33[5m",10);
                    temptoptr+=3;
               }
               else {
                    stzcpy(temptoptr,"\33[0m",10);
                    temptoptr+=3;
               }
               *tempsptr='m';
          }

          if (*tempsptr == ' ' && !hitcolon) {
               numwords++;
               *tempsptr=0;
               words[numwords-1]=temptoptr+1;
               if (numwords > PRMLIM) {
                    numwords--;
                    tempsptr[1]=0;
               }
          }
          if (*tempsptr == ':' && !hitcolon) {
               hitcolon=1;
               words[numwords-1]++;
          }

          *temptoptr=*tempsptr;
          tempsptr++;
          temptoptr++;
     } while (*tempsptr != 0 && temptoptr-tempbuff < BUFSIZE-10);

     if (displayflags) {
          stzcpy(temptoptr,"\33[0m",10);
     }
     else {
          *temptoptr=0;
     }

     if (*words[numwords-1] == 0) {
          numwords--;
     }

     for (i=numwords ; i < MINPRM ; i++) {
          words[i]="";
     }

     return;
}

/* who does the line come from? */
void
getnickname(char *startptr)
{





     stzcpy(fromwhom,startptr+1,NIKSIZ);
     strrpl(fromwhom,'!',0);
     strrpl(fromwhom,' ',0);
}

void
newnickname(char *where)           /* change the nickname of this user */
{
     stzcpy(ircptr->oldnick,ircptr->nickname,NIKSIZ);
     stzcpy(ircptr->nickname,where,NIKSIZ);
     for (i=0 ; i < NIKSIZ-1 ; i++) {
          if (ircptr->nickname[i] == ' ') {
               ircptr->nickname[i]='_';
          }
     }
     stzcpy(ircptr->priv,spr("PRIVMSG ",ircptr->nickname),PFXSIZ);
     stzcpy(ircptr->notice,spr("NOTICE ",ircptr->nickname),PFXSIZ);





     rmvwht(ircptr->nickname);

}

void
nextserver(void)                   /* go to the next server of the group */
{
     int currnum,currgroup;

     currnum=ircptr->servernum;
     currgroup=ircptr->servergroup;

     if (currgroup == 0) {
          usrptr->substt=NOSERV;
          btuinj(usrnum,CRSTG);
          return;
     }

     for (i=currnum+1,j=-1 ; i < numservers ; i++) {
          if (servers[i].group == currgroup) {
               stzcpy(ircptr->servername,servers[i].realname,SRVSIZ);
               ircptr->servernum=i;
               j=i;
               i=999;
          }
     }
     if (j == -1) {
          for (i=0 ; i < currnum ; i++) {
               if (servers[i].group == currgroup) {
                    stzcpy(ircptr->servername,servers[i].realname,SRVSIZ);
                    ircptr->servernum=i;
                    j=i;
                    i=999;
               }
          }
     }

     if (ircptr->servernum == currnum || ircptr->servernum < currnum) {

          usrptr->substt=NOSERV;
     }
     else {
          usrptr->substt=RECONN;
     }
     btuinj(usrnum,CRSTG);

}

void
nextdefault(void)                  /* choose a server for the channel list */
{
     TRACE("nextdefault");
     cd=0;
     return;


     for (i=cd+1,j=-1 ; i < numservers ; i++) { /* (sic) never reached */
          if (servers[i].group == DEFGROUP) {
               cd=i;
               j=i;
               i=999;
          }
     }
     if (j == -1) {
          for (i=0 ; i < cd ; i++) {
               if (servers[i].group == DEFGROUP) {
                    cd=i;
                    j=i;
                    i=999;
               }
          }
     }
     return;
}

void
clearips(void)                     /* forget the addresses of the servers */
{
     for (i=0 ; i < numservers ; i++) {
          if (!servers[i].fixed)
               servers[i].ip=0;
     }
     rtkick(dnsclr,clearips);

}

/* every 15 seconds: surcharges */
void
deduct(void)
{

     setmbk(ircmsg);
     for (i=0 ; i < nterms ; i++,othptr++) {
          othptr=&user[i];
          if (othptr->state == ircstate && othptr->substt == ONLINE) {
               tempptr=(struct userinfo *)vdaoff(i);
               do_surcharge(i,tempptr);
          }
     }
     rstmbk();

     rtkick(15,deduct);

}

void
lostcarr(void)                     /* end the session of this user */
{
     isondefault[usrnum]=0;

     if (usrptr->state == ircstate) {



          if (ircptr->mysocket > 0) {
               ircptr->myflags|=CLOSING;
               close_socket(ircptr->mysocket,CLSTMO);
               ircptr->mysocket=NOSOCK;
          }

          if (ircptr->dcculport > 0) {
               tempptr=ircptr;
               closedccul(ircptr->dccsock);
          }

          if (ircptr->dccsock > 0) {
               close_socket(ircptr->dccsock,CLSTMO);
               ircptr->dccsock=NOSOCK;
          }

          if (ircptr->chatsock > 0) {
               close_socket(ircptr->chatsock,CLSTMO);
               ircptr->chatsock=NOSOCK;
          }

          if (ircptr->dccfile != NULL) {
               fclose(ircptr->dccfile);
               ircptr->dccfile=NULL;
          }


          if (access(spr("TCPIRC\\TCPIR%d.FIL",usrnum),0) == 0) {
               unlink(spr("TCPIRC\\TCPIR%d.FIL",usrnum));
          }
          if (access(spr("TCPIRC\\DCCUP%d",usrnum),0) == 0) {
               unlink(spr("TCPIRC\\DCCUP%d",usrnum));
          }
          setmem(vdaptr,vdasiz,0);
     }

}

/* system shutdown */
void
irc_shutdown(void)
{
     clsmsg(ircmsg);
     clsbtv(ircbtv);

}
void
check_dualdefault(char *srvnam,char *rcvd)
{                                  /* a server says its own name: take it if it only adds to ours */
     char *tmpptr;









     if (!sameto(srvnam,rcvd)) {
          stzcpy(srvnam,rcvd,SRVSIZ);
          tmpptr=skpwrd(srvnam);
          *tmpptr=0;
          if (debug) {
               shocst("IRC Debug: DUAL DEFAULT SERVER FOUND!","%-60.60s",srvnam);
          }
     }

     else if (debug) {
          shocst("IRC Debug: Default Server Not Dual","");
     }

}

void
start_surcharge(int unum,struct userinfo *irc) /* start the surcharge */
{





     irc->surch=0;


     if (ircrate <= 0) {
          return;
     }
     if (!(user[unum].flags&MASTER))

          /* ...who pay for their time, or have the SURKEY key...            */

          if (!(user[unum].cltptr->flags&CRDXMT) ||
              (surkey != NULL && *surkey != 0 && uhskey(uacoff(unum)->userid,surkey)))

               /* ...and don't have the NSURKEY key                          */

               if (!(nsurkey != NULL && *nsurkey != 0 && uhskey(uacoff(unum)->userid,nsurkey)))





                    if (!otstcrd(unum,(long)(ircrate/4),1)) {

                         prfmsg(SURCHN);
                         outprf(unum);
                         kick_out(unum);
                    }
                    else {
                         prfmsg(SURCH,ircrate);
                         outprf(unum);
                         irc->surch=ircrate;
                    }

}
void
end_surcharge(int unum,struct userinfo *irc) /* end the surcharge */
{



     if (irc->surch != 0) {
          prfmsg(SURCHE);
          outprf(unum);
          irc->surch=0;
     }
}
int
check_surcharge(int unum)          /* can this user pay the surcharge? */
{



     if (ircrate <= 0) {
          return(1);
     }
     if (!(user[unum].flags&MASTER))

          /* ...who pay for their time, or have the SURKEY key...            */

          if (!(user[unum].cltptr->flags&CRDXMT) ||
              (surkey != NULL && *surkey != 0 && uhskey(uacoff(unum)->userid,surkey)))

               /* ...and don't have the NSURKEY key                          */

               if (!(nsurkey != NULL && *nsurkey != 0 && uhskey(uacoff(unum)->userid,nsurkey)))





                    if (!otstcrd(unum,(long)(ircrate/4),1)) {

                         return(0);
                    }


     return(1);
}

void
do_surcharge(int unum,struct userinfo *irc)
{                                  /* take the surcharge for 15 seconds */



     if ((irc->surch != 0 && !odedcrd(unum,(long)(irc->surch/4),1,1)) ||
         (!(user[unum].cltptr->flags&CRDXMT) && ircrate > 0 && uacoff(unum)->creds == 0)) {
          prfmsg(LFTCRD);
          outprf(unum);
          kick_out(unum);
     }
}
void
kick_out(int unum)                 /* no credits left: end the session */
{
     int unmsav;
     struct userinfo *tsav;

     unmsav=usrnum;
     curusr(unum);

     tsav=tempptr;

     usrptr->substt=LEAVE;
     lostcarr();
     btuinj(usrnum,CRSTG);

     tempptr=tsav;
     usrnum=unmsav;
     curusr(unmsav);
}
char *
srv_parse(int what,char *name)
{                                  /* a part of "#name/address:port" 0=name, 1=address, 2=port */
     static char retval[50];
     char *tptr,*tptr2;
     int itmp;













     switch (what) {
     case 0:
          if (name != NULL && *name == '#') {
               stzcpy(retval,name+1,50);
               tptr=strchr(retval,'/');
               if (tptr != NULL) {
                    *tptr=0;
               }
               return(retval);
          }
          return(name);

     case 1:
          if (name != NULL && *name == '#') {
               stzcpy(retval,name+1,50);
               tptr=strchr(retval,'/');
               if (tptr != NULL) {
                    *tptr=0;
                    tptr++;
                    tptr2=strchr(tptr,':');
                    if (tptr2 != NULL)
                         *tptr2=0;
                    return(tptr);
               }
               return(retval);
          }
          return(name);

     case 2:
          itmp=0;
          if (name != NULL && *name == '#') {
               stzcpy(retval,name+1,50);
               tptr=strchr(retval,':');
               if (tptr != NULL) {
                    itmp=atoi(tptr+1);
               }
          }
          if (itmp == 0)
               itmp=defprt;
          return(spr("%u",itmp));
     }
     return(name);


}
void
pong(int sock,char *stg)           /* answer a PING of the server */
{
     send(sock,spr("PONG %s\r\n",stg),strlen(stg)+7,0);
}

void
init_join(struct userinfo *iu)     /* join the start-up channel */
{



     if (iu->myflags&TOJOIN) {
          send(iu->mysocket,spr("JOIN %s\r\n",iu->defaultchan),strlen(iu->defaultchan)+7,0);
          iu->myflags|=NEWNAMS;

          stzcpy(iu->channame,iu->defaultchan,CHNSIZ);
          sprintf(sendbuff,"NAMES %s\r\n",iu->channame);
          send(iu->mysocket,sendbuff,strlen(sendbuff),0);
          iu->myflags&=~TOJOIN;
     }
}
void EXPORT
irc_del(char *userid)              /* an account has been deleted */
{
     setbtv(ircbtv);
     if (obtbtv(NULL,userid,0,5)) {
          delbtv();
     }
     rstbtv();
}
