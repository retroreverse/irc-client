/***************************************************************************
 *                                                                         *
 *   TCPIRC.H                                                              *
 *                                                                         *
 *   IRC Client for MajorTCP/IP: constants and structures.                 *
 *                                                                         *
 ***************************************************************************/

#ifndef __TCPIRC_H
#define __TCPIRC_H

#define NIKSIZ      10             /* size of a nickname                   */
#define CHNSIZ      15             /* size of a channel name               */
#define TOPSIZ      80             /* size of a topic                      */
#define SRVSIZ      50             /* size of a server name                */
#define INFSIZ      80             /* size of USERINFO in the data file    */
#define FILSIZ      13             /* size of a DOS file name              */
#define HSTSIZ      30             /* size of our own host name            */
#define TXTSIZ      50             /* size of an operator/user mark        */
#define DSCSIZ      55             /* size of a topic in the channel list  */
#define PFXSIZ      80             /* size of a "PRIVMSG nick" prefix      */
#define WHSSIZ      64             /* longest name for a whisper           */
#define MAXUSR      50             /* users remembered per channel         */
#define MAXFOR      20             /* users that can be forgotten          */
#define NSERVERS    20             /* servers in the CNF options           */
#define NADTWD      20             /* "adult" words in the CNF options     */
#define MAXTRM      256            /* channels of the BBS                  */
#define MAXPRM      256            /* parameters of a line                 */
#define PRMLIM      250            /* ...parse() uses                      */
#define MINPRM      8              /* ...always pointing to something      */
#define BUFSIZE     1024           /* size of the work areas               */
#define RCVSIZ      512            /* bytes taken from a socket at a time  */
#define BTVSIZ      250            /* record size of TCPIRC.DAT            */

#define NOGROUP     255            /* group of an empty server entry       */
#define DEFGROUP    1              /* group of the default server          */
#define DEFPORT     6667           /* default IRC port                     */
#define ULPORT      6000           /* first port for DCC uploads           */
#define OUTFULL     3000           /* btuoba(): room needed to go on       */
#define TRACE(where) ((void)0)     /* trace point; compiled out here       */
#define DCCWAIT     60             /* seconds a DCC offer stays open       */

                                   /* substates                            */
#define ENTRY       0              /*   entering the module                */
#define ASKPORT     1              /*   port number                        */
#define ASKSRV      2              /*   server or group                    */
#define ASKNICK     5              /*   nickname                           */
#define WAITCON     6              /*   connecting                         */
#define ONLINE      7              /*   talking to the server              */
#define RECONN      8              /*   connect to the next server         */
#define NEWNICK     9              /*   nickname was in use                */
#define NOSERV      10             /*   no server left                     */
#define LOSTCON     11             /*   server has closed the connection   */
#define LEAVE       12             /*   leave the module                   */
#define EDITOR      13             /*   enter the data editor              */
#define EDNICK      14             /*   ...nickname                        */
#define EDCHAN      15             /*   ...start-up channel                */
#define EDGROUP     17             /*   ...start-up group                  */

                                   /* session flags                        */
#define ACTIVE      0x0001         /*   user has typed a command           */
#define JOINED      0x0002         /*   user has seen a channel            */
#define ISCTCP      0x0004         /*   last line was a CTCP message       */
#define DCCXFR      0x0008         /*   DCC download in progress           */
#define DCCCHT      0x0010         /*   DCC chat in progress               */
#define NEWNAMS     0x0020         /*   next list of names is a new one    */
#define ISNOTE      0x0040         /*   CTCP message came as a NOTICE      */
#define CTCPOK      0x0080         /*   CTCP commands are on               */
#define DNSDONE     0x0100         /*   server name has been looked up     */
#define DNSGOOD     0x0200         /*   ...successfully                    */
#define CLOSING     0x0400         /*   we are closing the connection      */
#define LISTING     0x0800         /*   user has asked the server for LIST */
#define TOJOIN      0x1000         /*   start-up channel not yet joined    */
#define SHORTLST    0x2000         /*   list names of channels only        */
#define NAMESEEN    0x4000         /*   server has told its own name       */
#define QUITING     0x8000         /*   user has typed "quit"              */

                                   /* flags of the channel list            */
#define LSTBUSY     0x0002         /*   list is being fetched              */
#define LSTDONE     0x0400         /*   list is complete                   */
#define LSTSEEN     0x4000         /*   server has told its own name       */

struct userinfo {                  /* IRC session (in the VDA)             */
     char cminfo[40];              /*   +8: "nickname on channel"          */
     char defaultchan[40];         /*   start-up channel                   */
     char channame[40];            /*   current channel                    */
     char chantopic[TOPSIZ];       /*   its topic                          */
     int numhere;                  /*   its number of users                */
     char whoishere[MAXUSR][NIKSIZ];    /* ...their nicknames              */
     char whoop[MAXUSR];           /*   ...are they operators?             */
     char servername[SRVSIZ];      /*   server name                        */
     unsigned serverport;          /*   its port                           */
     unsigned long serverip;       /*   its IP address                     */
     int servernum;                /*   its index in servers[] (-1=none)   */
     int servergroup;              /*   its group (0=none)                 */
     int mysocket;                 /*   its socket (-1=none)               */
     char userid[UIDSIZ];          /*   User-ID                            */
     char nickname[NIKSIZ];        /*   nickname                           */
     char oldnick[NIKSIZ];         /*   previous nickname                  */
     char email[30];               /*   internet name                      */
     char priv[PFXSIZ];            /*   "PRIVMSG " and nickname            */
     char notice[PFXSIZ];          /*   "NOTICE " and nickname             */
     unsigned myflags;             /*   session flags                      */
     unsigned idletick;            /*   time of the last input             */
     char lastwhisper[WHSSIZ];     /*   user last whispered to             */
     int listnum;                  /*   list channels with so many users   */
     int flushing;                 /*   discard output of the server?      */
     char userinfo[256];           /*   answer to CTCP USERINFO            */
     int emptychan;                /*   LIST has given something           */
     char dccfilename[FILSIZ];     /*   DCC file: name                     */
     int dccsock;                  /*   ...socket                          */
     unsigned long dccip;          /*   ...IP address of the sender        */
     unsigned dccport;             /*   ...port of the sender              */
     unsigned long dccfilelen;     /*   ...size                            */
     unsigned long dccfilesofar;   /*   ...bytes received                  */
     unsigned dccticker;           /*   ...time of the offer               */
     FILE *dccfile;                /*   ...file                            */
     char dcculname[FILSIZ];       /*   DCC upload: name                   */
     unsigned long dccullen;       /*   ...size                            */
     unsigned long dcculfsf;       /*   ...bytes sent so far               */
     int dcculport;                /*   ...port                            */
     int chatsock;                 /*   DCC chat: socket                   */
     unsigned long chatip;         /*   ...IP address                      */
     unsigned chatport;            /*   ...port                            */
     char chatnick[NIKSIZ];        /*   ...nickname                        */
     unsigned chatticker;          /*   ...time of the offer               */
     char *actionstart;            /*   text of an ACTION                  */
     struct sockaddr sockinfo;     /*   address of the server              */
     struct sockaddr dccsockinfo;  /*   address of a DCC sender            */
     struct sockaddr chatsockinfo; /*   address of a DCC chat              */
     int numforget;                /*   number of forgotten users          */
     char forget[MAXFOR][NIKSIZ];  /*   ...their nicknames                 */
     int listat;                   /*   list of channels: position         */
     char listalph;                /*   ...first character wanted          */
     char listsearch[15];          /*   ...text wanted                     */
     int counter;                  /*   ...number of channels shown        */
     unsigned starttick;           /*   time of entry                      */
     unsigned long bytes;          /*   bytes received                     */
     int surch;                    /*   surcharge in effect                */
     struct savedata {             /*   user preferences (TCPIRC.DAT)      */
          char userid[UIDSIZ];     /*     User-ID                          */
          char nickname[NIKSIZ];   /*     nickname                         */
          char startchan[40];      /*     start-up channel                 */
          char userinfo[INFSIZ];   /*     answer to CTCP USERINFO          */
          char group[50];          /*     start-up group                   */
          char spare[40];
     } savedata;                   /*     ...being edited                  */
     int firsttime;                /*   first time in?                     */
};

#define ircptr ((struct userinfo *)vdaptr)

struct Servers_Defs {              /* server in the CNF options            */
     char name[SRVSIZ];            /*   the option itself                  */
     char realname[SRVSIZ];        /*   host name                          */
     unsigned long ip;             /*   IP address (0=not known)           */
     unsigned port;                /*   port                               */
     char group;                   /*   group (NOGROUP=empty entry)        */
     char fixed;                   /*   is the address in the CNF option?  */
};

struct list {                      /* list of channels: names              */
     char name[CHNSIZ];
};

struct list2 {                     /* list of channels: what is not text   */
     int listnum;                  /*   number of users                    */
     char adult;                   /*   does it have an "adult" word?      */
};

struct desc {                      /* list of channels: topics             */
     char desc[DSCSIZ];
};

struct points {                    /* list of channels: sorted index       */
     int alpha;                    /*   of the list in use                 */
     int tempalpha;                /*   of the list being fetched          */
};

#endif                             /* __TCPIRC_H                           */
