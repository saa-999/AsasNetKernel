#ifndef ACCEPT_H
#define  ACCEPT_H

#include "asas/net/socket.h"
#include "../../src/mm/conn_pool.h"
#include "asas/event/events.h"

AsasEngine_t *engine_attach(conn_node_t *node, int max_events, socket_t *sock);

#endif
