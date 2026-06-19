#include <stdint.h>
#include <stddef.h>

#define ASAS_CONN_DEFAULT 4096
#define CACHE_LINE 64

typedef struct __attribute__((aligned(CACHE_LINE))) conn_node{
 union{

	 int fd ;
	 uint32_t statit;
	 uint32_t epoll_events;
 }active;	 

 struct conn_node *next;
}conn_node_t;

typedef struct {

conn_node_t *pool_array;
conn_node_t *free_head;
size_t available_count;

}connPool_t;
