#include "other_app.h"
#include "devmodule.h"
#include "ring.h"

/************************************************************************************
* @fn      初始化
*/
static void other_func_init(void)
{
	
}


/***********************************************************************/
static void procOtherMsg(int msgtype,int p1,int p2) {
	switch(msgtype) {
		case DEVMSG_TIMER10ms:
			break;
		case DEVMSG_TIMER1s:
			break;
		default :
			break;
	}
}

const S_DEV otherfunc = {
		other_func_init,
		NULL,
		NULL,
		NULL,
		procOtherMsg
};

