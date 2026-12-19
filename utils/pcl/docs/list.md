# PCList

- PCList is PCL's List implementation.

## Header

- `pcl/list.h`

## Structures

- The `List_t` and `Node_t` types, as-well-as the typedefs

```c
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
```

## API Functions

### `List_t* new_list();`

- Returns: A pointer to the list.
- What: Create a new list
- Error: NULL on error allocating list.

### `int append_list(List_t* list, void* data);`

- Returns: Success code.
- What: Append to a list
- Error: -1 on error

### `void* uappend_list(List_t* list);`

- Returns: A pointer to the unappended Node Data
- What: Unappends to a list
- Error: NULL on error

### `void* append_index_list(List_t* list, void* data, Index_t index);`

- Returns: A pointer to the replaced data (meaning the data that was in `index`)
- What: Replaces data at `index` with `data`
- Error: NULL on error

### `void* uappend_index_list(List_t* list, Index_t index);`

- Returns: A pointer to the removed data (the data that was in `list` at `index`)
- What: Removes data at a certian `index`
- Error: NULL on error

### `List_Size_t list_length(const List_t *list);`

- Returns: Size of the list
- What: Get the lenght of the list
- Error: No error

### `void destroy_list(List_t* list);`

- Returns: Nothing
- What: Destroies the allocated list
- Error: No error