#include "asas/event/events.h"
#include "asas/kerror.h"
#include "asas/net/socket.h"
//#include "asas/event/epoll.h"
#include "asas/mm/net_buf.h"
//#include "asas/platform.h"
#include <stdio.h>
#include <stdlib.h>
#include "../../src/net/tcp-server/accept.h"
#include <arpa/inet.h>
#include <netinet/in.h>

#define TCP_ARG    "-tcp"
#define UDP_ARG    "-udp"
#define IPV4_ARG   "-v4"
#define IPV6_ARG   "-v6"
#define ANYIP_ARG  "-any_ip"
#define PORT_ARG   "--port"

#define TCP_PENDING 0x001
#define UDP_PENDING 0x002

static void print_conn(accp_t *c)
{
    char ip[INET6_ADDRSTRLEN];
    int port = 0;

    if (c->adrr.ss_family == AF_INET) {
        struct sockaddr_in *a = (struct sockaddr_in *)&c->adrr;
        inet_ntop(AF_INET, &a->sin_addr, ip, sizeof ip);
        port = ntohs(a->sin_port);
    } else if (c->adrr.ss_family == AF_INET6) {
        struct sockaddr_in6 *a = (struct sockaddr_in6 *)&c->adrr;
        inet_ntop(AF_INET6, &a->sin6_addr, ip, sizeof ip);
        port = ntohs(a->sin6_port);
    } else {
        snprintf(ip, sizeof ip, "unknown");
    }

    printf("new connection: fd=%d ip=%s port=%d\n", c->fd, ip, port);
}

static inline config_t* press(int argc, char* argv[], config_t* config);
static int chareq(const char* y, const char* x);
static int run(asas_arena_t *pool ,  accp_t**out_head , AsasEngine_t *engine);

int main(int argc, char* argv[]){
  
  asas_arena_t* pool = asas_arena_create(4094);
  config_t *config = (config_t*)asas_arena_alloc(pool, sizeof(config_t));

  
  if(config == NULL) return -1;
  config->ip = (ip_config_t*)asas_arena_alloc(pool, sizeof(ip_config_t));
  if(config->ip == NULL) return -1;
  config->port = NULL;
  config = press(argc, argv, config);
  if(config == NULL) return -1;
  
  socket_t* sock = init_socket(config);
  puts("server is run");
  
  AsasEngine_t *engine = engine_attach(10, sock);
  accp_t** out_head = asas_arena_alloc(pool , sizeof(accp_t*) * 10);
      while (1) {
        
        int r = run(pool ,out_head , engine);
        printf("result: %d\n", r);
	
	for (accp_t *c = *out_head; c != NULL; c = c->next)
        print_conn(c);
}
      
}



int run(asas_arena_t *pool ,  accp_t**out_head ,AsasEngine_t *engine){


  if(engine == NULL){
    printf("ENGINE: %s" , asas_kstrerror());
    return -1;
  }
  asas_event_t *asEn = asas_arena_alloc(pool, sizeof(*asEn) * 10);
  int sc = run_acp(pool , engine
		   , 10,
		   out_head
		   , asEn);

  
  return sc;
}






















static inline config_t* press(int argc, char* argv[], config_t* config){
  uint8_t pending = 0; 

  for(int i = 1; i < argc; i++){

    if(chareq(argv[i], TCP_ARG)){
      config->flags = TCP;
      pending = TCP_PENDING;
      continue;
    }

    if(chareq(argv[i], UDP_ARG)){
      config->flags = UDP;
      pending = UDP_PENDING;
      continue;
    }

    if(chareq(argv[i], PORT_ARG)){
      if(i + 1 >= argc)
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
          "ASAS::PRESS port is not wirt  --port -> 8080  <-(error port press)", NULL);

      port_t* node = (port_t*)malloc(sizeof(port_t));
      if(node == NULL)
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
          "ASAS::PRESS malloc failed for port node", NULL);

      node->flags = (pending == UDP_PENDING) ? UDP : TCP;
      node->port  = argv[++i];
      node->next  = NULL;

  
      if(config->port == NULL){
        config->port = node;
      } else {
        port_t* cur = config->port;
        while(cur->next) cur = cur->next;
        cur->next = node;
      }
      continue;
    }

    if(chareq(argv[i], IPV4_ARG)){
      config->ip->flags = IPV4;
      if(i + 1 < argc) config->ip->ip = argv[++i];
      else ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
             "ASAS::PREES -v4 [' your ip '] error press ", NULL);
      continue;
    }

    if(chareq(argv[i], IPV6_ARG)){
      config->ip->flags = IPV6;
      if(i + 1 < argc) config->ip->ip = argv[++i];
      else ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
             "ASAS::PREES -v6 [' your ip '] error press ", NULL);
      continue;
    }

    if(chareq(argv[i], ANYIP_ARG)){
      config->ip->flags = IPANY;
      continue;
    }
  }

  return config;
}
static int chareq(const char* y, const char* x){
  while(*y && *x){
    if(*y != *x) return 0;
    y++;
    x++;
  }
  return *y == *x; 
}
