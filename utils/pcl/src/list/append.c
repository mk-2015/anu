#include <pcl/list.h>
#include <stdlib.h>

int append_list(List_t *list, void *data)
{
    if (!list) {
        return -1;
    }

    Node_t *node = calloc(1, sizeof(*node));
    if (!node) {
        return -1;
    }

    node->data = data;
    node->prev = list->tail;
    node->next = NULL;

    if (list->tail) {
        list->tail->next = node;
    } else {
        list->head = node;
    }

    list->tail = node;
    list->size += 1;

    return 0;
}

void *uappend_list(List_t *list)
{
    if (!list) {
        return NULL;
    }

    Node_t *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }

    node->prev = list->tail;
    node->next = NULL;

    if (list->tail) {
        list->tail->next = node;
    } else {
        list->head = node;
    }

    list->tail = node;
    list->size += 1;

    return node;
}

void *append_index_list(List_t *list, void *data, Index_t index)
{
    if (!list || index > list->size) {
        return NULL;
    }

    if (index == list->size) {
        if (append_list(list, data) != 0) {
            return NULL;
        }
        return list->tail;
    }

    Node_t *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }

    node->data = data;

    if (index == 0) {
        node->prev = NULL;
        node->next = list->head;
        if (list->head) {
            list->head->prev = node;
        }
        list->head = node;
        if (!list->tail) {
            list->tail = node;
        }
    } else {
        Node_t *current = NULL;
        if (index <= list->size / 2) {
            current = list->head;
            for (Index_t i = 0; i < index; ++i) {
                current = current->next;
            }
        } else {
            current = list->tail;
            for (Index_t i = list->size - 1; i > index; --i) {
                current = current->prev;
            }
        }

        node->prev = current->prev;
        node->next = current;
        if (current->prev) {
            current->prev->next = node;
        }
        current->prev = node;
    }

    list->size += 1;
    return node;
}

void *uappend_index_list(List_t *list, Index_t index)
{
    if (!list || index > list->size) {
        return NULL;
    }

    if (index == list->size) {
        return uappend_list(list);
    }

    Node_t *node = calloc(1, sizeof(*node));
    if (!node) {
        return NULL;
    }

    if (index == 0) {
        node->prev = NULL;
        node->next = list->head;
        if (list->head) {
            list->head->prev = node;
        }
        list->head = node;
        if (!list->tail) {
            list->tail = node;
        }
    } else {
        Node_t *current = NULL;
        if (index <= list->size / 2) {
            current = list->head;
            for (Index_t i = 0; i < index; ++i) {
                current = current->next;
            }
        } else {
            current = list->tail;
            for (Index_t i = list->size - 1; i > index; --i) {
                current = current->prev;
            }
        }

        node->prev = current->prev;
        node->next = current;
        if (current->prev) {
            current->prev->next = node;
        }
        current->prev = node;
    }

    list->size += 1;
    return node;
}

List_Size_t list_length(const List_t *list)
{
    if (!list) {
        return 0;
    }

    return list->size;
}