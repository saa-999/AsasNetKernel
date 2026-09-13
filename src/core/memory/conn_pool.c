#include "asas/core/pool_template.h"


ASAS_DEFINE_POOL(connPool_t, conn_node_t, "connPool_t")
ASAS_DEFINE_POOL(dataPool_t, data_node_t, "dataPool_t")
ASAS_DEFINE_POOL(ipPool_t, ip_node_t, "ipPool_t")

void return_conn_node(connPool_t *pool, conn_node_t *node){
    if(UNLIKELY_RETURN_FAIL(pool, node)){
        ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[Asas::ConnPool] Invalid pool or node pointer passed to free.");
    }
    if(UNLIKELY(node->status == 0) )ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::ConnPool] Critical: Attempted to double-free a connection node.");
    if(UNLIKELY(pool->available_count >= pool->capacity))ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::ConnPool] Critical: Pool full — probable double-free.");
    ASAS_CHECK_POOL_RECOVERY(pool , "[Asas::ConnPool] INFO: Capacity recovered. Connection starvation averted.");

    node->next = pool->free_head;
    pool->free_head = node;
    pool->available_count++;
    node->data_link = NULL;
    node->events = 0;
    node->fd = 0;
    node->status = 0;
}

void return_data_node(dataPool_t *pool, data_node_t *node){
   if(UNLIKELY_RETURN_FAIL(pool, node)){
       ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[Asas::DataPool] Invalid pool or node pointer passed to free.");
   }
   if(UNLIKELY(node->data == NULL) ){
        ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::DataPool] Critical: Attempted to double-free a data node.");
   }
   if(UNLIKELY(pool->available_count >= pool->capacity)){
        ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::DataPool] Critical: Pool full — probable double-free.");
   }
   ASAS_CHECK_POOL_RECOVERY(pool , "[Asas::DataPool] INFO: Memory pressure alleviated. Buffer capacity restored.");

    node->next = pool->free_head;
    pool->free_head = node;
    pool->available_count++;
    node->data = NULL;
}

void return_ip_node(ipPool_t *pool, ip_node_t *node){
    if(UNLIKELY_RETURN_FAIL(pool, node)) {
        ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[Asas::IpPool] Invalid pool or node pointer passed to free.");
    }
    if(UNLIKELY(node->payload_len == 0)) {
        ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::IpPool] Critical: Attempted to double-free an IP node.");
    }
    if(UNLIKELY(pool->available_count >= pool->capacity)) {
        ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::IpPool] Critical: Pool full — probable double-free.");
    }
    ASAS_CHECK_POOL_RECOVERY(pool,"[Asas::IpPool] INFO: Tracking capacity recovered. Pool stabilized.");

    node->next = pool->free_head;
    pool->free_head = node;
    pool->available_count++;
    node->payload_len = 0;
}
