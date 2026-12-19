#include <pcl/list.h>
#include <stdlib.h>

void destroy_list(List_t *list)
{
    if (!list) {
        return;
    }

    Node_t *current = list->head;
    while (current) {
        Node_t *next = current->next;
        free(current);
        current = next;
    }

    free(list);
}