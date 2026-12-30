/***************************************************************************
 *                                                                         *
 *   TCPLIB.H                                                              *
 *                                                                         *
 *   The part of Vircom's MajorTCP/IP library (TCPLIB.DLL, 2.00) that the  *
 *   IRC client uses.  Reconstructed from the calls and the debugging      *
 *   information in TCPIRC.DLL and from the exports of TCPLIB.DLL.         *
 *                                                                         *
 ***************************************************************************/

#ifndef __TCPLIB_H
#define __TCPLIB_H

typedef unsigned long longword;
typedef unsigned int word;
typedef unsigned char byte;
typedef unsigned char uchar;

#define AF_INET     2              /* internet address family              */
#define SOCK_STREAM 1              /* stream socket                        */
#define IPPROTO_TCP 6              /* TCP protocol number                  */
#define NOSOCK      -1             /* no socket                            */
#define SOCKERR     -1             /* error return of the socket calls     */
#define MSG_LINE    2              /* recv2(): return at the end of a line */
#define CLSTMO      90             /* close_socket(): time-out, in seconds */

                                   /* socket events, see setntfy()         */
#define EVTDATA     1              /*   data has arrived                   */
#define EVTDUP      2              /*   (not handled by the IRC client)    */
#define EVTCONN     4              /*   connected                          */
#define EVTCLOSE    8              /*   the other side has closed          */
#define EVTGONE     16             /*   the connection is gone             */
#define EVTPOLL     32             /*   look for data again                */
#define EVTACCP     256            /*   someone wants to connect           */
#define EVTSPARE    512            /*   (not handled by the IRC client)    */

#define EVTFIRST    (EVTDATA|EVTCONN|EVTCLOSE|EVTGONE|EVTPOLL)
#define EVTTALK     (EVTDATA|EVTCLOSE|EVTGONE|EVTPOLL)
#define EVTSEND     (EVTDATA|EVTCLOSE|EVTGONE)
#define EVTSERVE    (EVTSEND|EVTCONN|EVTDUP|EVTSPARE)

                                   /* error codes handed to a DNS callback */
#define DNSNONE     2              /*   no such host                       */
#define DNSTIMO     4              /*   the name server did not answer     */
#define DNSFAIL     255            /*   any other failure                  */

struct sockaddr {                  /* address of a socket                  */
     word s_type;                  /*   AF_INET                            */
     word s_port;                  /*   port number                        */
     longword s_ip;                /*   IP address                         */
     char s_spares[6];             /*   not used                           */
};

struct srvsock_desc {              /* a socket a server listens on         */
     int sockfd;                   /*   the socket                         */
     void *s;                      /*   its control block                  */
     int state;                    /*   its state                          */
     long timer;                   /*   time of the last change            */
};

struct tcpsrv {                    /* TCP server, see tcpsrvdef()          */
     struct tcpsrv *next;          /*   next server in the list            */
     char name[25];                /*   its name                           */
     int ports[5];                 /*   ports it listens on                */
     int nb;                       /*   number of sockets                  */
     struct srvsock_desc *sockets; /*   ...the sockets                     */
     int *pports;                  /*   ...their ports                     */
     int ver;                      /*   version of this structure          */
     word mss;                     /*   maximum segment size               */
     word notify_bits;             /*   events it wants to know of         */
     void (*notify_func)();        /*   ...routine to call                 */
};

struct tcpip_config {              /* configuration of MajorTCP/IP         */
     int linkup;                   /*   is the library up and running?     */
     char version[22];             /*   version of the library             */
     longword baseip;              /*   IP address of this system          */
     longword netmask;             /*   network mask                       */
     word mss;                     /*   maximum segment size               */
     longword dns[2];              /*   name servers                       */
     char curdns;                  /*   ...the one in use                  */
     char locspc;                  /*   replacement of a space in names    */
     char locspcm;                 /*   ...in mail addresses               */
     int galalias;                 /*   use the aliases of the BBS?        */
     char spare1[35];
     char *smtp_exppfx;            /*   mail: prefix of the exporter       */
     char *smtp_wdir;              /*   ...work directory                  */
     int smtp_usealias;            /*   ...use aliases?                    */
     FILE *smtpmb;                 /*   ...message file                    */
     int smtpdsg;                  /*   ...data segment                    */
     int (*smtp_sndmsg)();         /*   ...send a message                  */
     void *inetinfo;               /*   internet information of the users  */
     void (*smtp_multi_email_from)();
     int smtp_enabgtwy;            /*   ...is there a gateway?             */
     int smtp_gtwyloco;            /*   ...is it a local one?              */
     char spare2[56];
     char *nntp_exppfx;            /*   news: prefix of the exporter       */
     char *nntp_wdir;              /*   ...work directory                  */
     FILE *nntpdmb;                /*   ...message file                    */
     int nntpdsg;                  /*   ...data segment                    */
     int multi;                    /*   more than one IP address?          */
     char multi_low_ip;            /*   ...lowest one                      */
     char multi_high_ip;           /*   ...highest one                     */
     int (*is_myip)();             /*   ...is this one of them?            */
     char spare3[66];
     char *(*web2dir)();           /*   web server                         */
     void (*web2hitcount)();
     char spare_web2[120];
     char spare4[384];
     char realhost[128];           /*   real host name                     */
     char mailfrom[128];           /*   host name in mail addresses        */
     char organization[80];        /*   name of the organization           */
     char id_root[20];             /*   user name given to servers, if any */
     char spare5[492];
     char *(*signature)();         /*   signature of a user                */
     char *(*alias2uid)();         /*   User-ID of an internet name        */
     char *(*uid2alias)();         /*   internet name of a User-ID         */
     char *(*is_slipip)();         /*   whose SLIP address is this?        */
     int (*unum_inftpd)();         /*   is this channel in the FTP server? */
     int (*is_inc_port)();         /*   is this channel an incoming call?  */
};

extern struct tcpip_config tcfg;
extern int tcp_errcode;            /* error code of the last call          */
extern int tcp_suberrcode;         /* more detailed error code             */

void _export init__tcplib(void);
char *inet_ntoa(longword addr);
longword inet_addr(char *name);
int dnslookup(char *name,longword *addr,int hint,
              void (*whndun)(int ret,int sockfd,int hint));
int socket(int family,int type,int protocol);
int close_socket(int sockfd,int timeout);
int send(int sockfd,char *data,int nbytes,int flags);
int recv(int sockfd,char *data,int nbytes,int flags);
int recv2(int sockfd,char *data,int nbytes,int flags);
int connect(int sockfd,struct sockaddr *name,int namelen);
int accept(int sockfd,struct sockaddr *name,int *namelen);
char *tcperror(int code);
word setntfy(int sockfd,word what,void (*rouptr)(int sockfd,word what));
void tcpsethint(int sockfd,int hint);
int tcpgethint(int sockfd);
int tcpsrvdef(int port,int backlog,void (*rouptr)(int sockfd,word what));
char *gethostname(char *buffer,int size);
char *getdomainname(char *buffer,int size);
char *tcp_pool_malloc(unsigned nbytes);

#endif                             /* __TCPLIB_H                           */
