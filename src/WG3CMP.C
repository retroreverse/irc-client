#include "gcomm.h"
#include "majorbbs.h"

/* structure of a channel, for modules that used the user[] array */
struct user *
usroff(int usrnum)
{
     return(&user[usrnum]);
}
