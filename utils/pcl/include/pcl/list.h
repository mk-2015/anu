#pragma once

/*
 * PCL's Doubly Linked List implementation.
 * Used by the registry for PCL's Process
 * Manager's tracking of processes.
 */

typedef unsigned long List_Size_t;
typedef unsigned long Index_t;

typedef struct Node
{
    void *data;

    struct Node *next;
    struct Node *prev;
} Node_t;

typedef struct
{
    Node_t *head;
    Node_t *tail;

    List_Size_t size;
} List_t;

List_t* new_list();
int append_list(List_t* list, void* data);
void* uappend_list(List_t* list);
void* append_index_list(List_t* list, void* data, Index_t index);
void* uappend_index_list(List_t* list, Index_t index);
void destroy_list(List_t* list);
List_Size_t list_length(const List_t *list);