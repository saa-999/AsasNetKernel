#include <stdlib.h>
#include <string.h>
#include "prog.h"
#include <libxml2/libxml/parser.h>
#include <libxml2/libxml/tree.h>

static inline char* sys_fast_dup(const char *src) {
    if (!src) return NULL;
    size_t len = strlen(src) + 1;
    char *dst = malloc(len);;
    if (dst) memcpy(dst, src, len);
    return dst;
}

static void flatten_xml_nodes(xmlNode *node, AsasObjectXmL *obj) {
    xmlNode *cur;
    for (cur = node; cur; cur = cur->next) {
        if (cur->type == XML_ELEMENT_NODE) {
            if (!cur->children || cur->children->type == XML_TEXT_NODE) {
                xmlChar *content = xmlNodeGetContent(cur);
                if (content) {
                    AsasConfigItem *item = malloc(sizeof(AsasConfigItem));
                    if (item) {
                        item->key = sys_fast_dup((const char *)cur->name);
                        item->value = sys_fast_dup((const char *)content);
                        item->result = NULL;
                        item->error_message = NULL;
                        item->next = obj->config_items;
                        obj->config_items = item;
                    }
                    xmlFree(content);
                }
            }
        }
        flatten_xml_nodes(cur->children, obj);
    }
}

AsasObjectXmL* asas_setting_init(const char *path) {
    if (!path) return NULL;
    xmlDoc *doc = xmlReadFile(path, NULL, XML_PARSE_NOBLANKS | XML_PARSE_NOERROR | XML_PARSE_NOWARNING);
    if (!doc) return NULL;
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        xmlFreeDoc(doc);
        return NULL;
    }
    AsasObjectXmL *obj = malloc(sizeof(AsasObjectXmL));
    if (!obj) {
        xmlFreeDoc(doc);
        return NULL;
    }
    obj->item = sys_fast_dup((const char *)root->name);
    obj->config_items = NULL;
    flatten_xml_nodes(root->children, obj);
    xmlFreeDoc(doc);
    return obj;
}

const char* asas_setting_get(AsasObjectXmL *obj, const char *key) {
    if (!obj || !key) return NULL;
    AsasConfigItem *cur = obj->config_items;
    while (cur) {
        if (strcmp(cur->key, key) == 0) return cur->value;
        cur = cur->next;
    }
    return NULL;
}

void asas_setting_free(AsasObjectXmL *obj) {
    if (!obj) return;
    AsasConfigItem *cur = obj->config_items;
    while (cur) {
        AsasConfigItem *nxt = cur->next;
        free(cur->key);
        free(cur->value);
        free(cur);
        cur = nxt;
    }
    free(obj->item);
    free(obj);
}