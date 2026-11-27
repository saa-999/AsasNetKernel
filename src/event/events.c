#include <stdint.h>
#include "asas/net/socket.h"
#include "asas/event/epoll.h"

#define NOT_IMPLEMENTAION 0x0001

int tcp(){
  return NOT_IMPLEMENTAION;
}

int udp(){
  return NOT_IMPLEMENTAION;
}

int  who_am_i(AsasEngine_t* engine , asas_event_t* asEv , int max){

  int n = asas_wait(engine , -1 , asEv , max);

  if(n == 0 ) return n;
  if(n < 0) return n;

  for(int i = 0; i < n ; i++){
    
    socket* s = asEv[i].data.ptr;

    if(s->flags == UDP){
      udp();
      continue;
     
    }

    if(s->flags == TCP){
      tcp();
      continue;
    }
   }
}
