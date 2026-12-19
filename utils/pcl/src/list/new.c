#include <pcl/list.h>
#include <stdlib.h>

List_t *new_list(void)
{
    List_t *list = calloc(1, sizeof(*list));
    if (!list) {
        return NULL;
    }

    return list;
}