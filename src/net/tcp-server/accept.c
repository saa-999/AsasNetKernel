#include "asas/event/epoll.h"
#include "asas/event/events.h"
#include "asas/platform.h"
#include "mm/conn_pool.h"
#include "asas/kerror.h"
#include "asas/net/socket.h"
#include "asas/compiler.h"


AsasEngine_t *engine_attach(conn_node_t *node, int max_events, socket_t *sock)
{
    if (!node || !node->data_link || !sock || max_events <= 0)
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
                                "ASAS::NET invalid args in engine_attach", NULL);

    AsasEngine_t *eng = asas_create(max_events);
    if (!eng)
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_NOMEM, "ASAS::NET engine create failed", NULL);

    if (UNLIKELY(asas_control(eng, ASAS_CTL_ADD, node->fd, ASAS_POLLIN, sock) < 0)) {
        asas_destroy(eng);          
        return NULL;
    }

    node->data_link->data = eng;    
    return eng;
}

