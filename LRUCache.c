#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef struct qnode
{
    int key;
    char value[50];
    struct qnode *next;
    struct qnode *prev;
} qnode;

typedef struct Block
{
    // open addressing where hashmap entry will have key , address of qnode as dll

    int key;
    bool deleted;
    qnode *node;

} Block;

int hashfun(Block **arr, int capacity, int key)
{
    if (capacity <= 0 || arr == NULL)
    {
        return -1;
    }

    int start = ((key % capacity) + capacity) % capacity;

    for (int i = 0; i < capacity; i++)
    {
        int idx = (start + i) % capacity;

        if (arr[idx] == NULL)
        {
            return -1;
        }

        if (arr[idx]->deleted == false && arr[idx]->key == key)
        {
            return idx;
        }
    }

    return -1;
}

int findEmptySlot(Block **arr, int capacity, int key)
{
    if (capacity <= 0 || arr == NULL)
    {
        return -1;
    }

    int start = ((key % capacity) + capacity) % capacity;
    int firstDeleted = -1;

    for (int i = 0; i < capacity; i++)
    {
        int idx = (start + i) % capacity;

        if (arr[idx] == NULL)
        {
            if (firstDeleted != -1)
            {
                return firstDeleted;
            }
            return idx;
        }

        if (arr[idx]->deleted == true && firstDeleted == -1)
        {
            firstDeleted = idx;
        }
    }

    return firstDeleted;
}

Block **createCache(int capacity)
{
    Block **arr = (Block **)malloc(capacity * sizeof(Block *));

    for (int i = 0; i < capacity; i++)
    {
        arr[i] = NULL;
    }

    return arr;
}

void put(Block **arr, int capacity, int argkey, char *argvalue, int *currsize, qnode **head, qnode **tail)
{
    // search before inserting that key if present in arr map , if yes then simply update it with its  qnode->value as argvalue and place it at front of dll after head

    int idx = hashfun(arr, capacity, argkey);

    if (idx != -1)
    {
        // update as map has already entry of it
        strcpy(arr[idx]->node->value, argvalue);

        // insert it at head if not
        if ((*head)->next == arr[idx]->node)
        {
            // already at head
            return;
        }

        qnode *curr = arr[idx]->node;
        qnode *currprev = curr->prev;
        qnode *currnext = curr->next;

        curr->next = NULL;
        curr->prev = NULL;

        currprev->next = currnext;
        currnext->prev = currprev;

        curr->next = (*head)->next;
        curr->prev = (*head);

        (*head)->next->prev = curr;
        (*head)->next = curr;
    }
    else
    {
        // find empty block where we can insert the entry in arr
        // insert a newnode but check if capacity should not exeed
        if (*currsize == capacity)
        { // if exceed remove last node as lru and insert new node at after head
            qnode *temp = (*tail)->prev;
            qnode *pr = temp->prev;

            int targetKey = temp->key; // key to remove

            pr->next = (*tail);
            (*tail)->prev = pr;

            temp->prev = NULL;
            temp->next = NULL;

            free(temp);

            // remove entry in map also for that lru
            int targetidx = hashfun(arr, capacity, targetKey);
            if (targetidx != -1)
            {
                arr[targetidx]->deleted = true;
                arr[targetidx]->node = NULL;
            }
        }

        else
            *currsize += 1;

        qnode *newnode = (qnode *)malloc(sizeof(qnode));
        newnode->key = argkey;
        strcpy(newnode->value, argvalue);

        // insert after head as mru
        qnode *afterhead = (*head)->next;
        newnode->next = afterhead;
        newnode->prev = (*head);

        (*head)->next = newnode;
        afterhead->prev = newnode;

        // insert in map arr
        Block *br = (Block *)malloc(sizeof(Block));
        br->key = argkey;
        br->deleted = false;
        br->node = newnode;

        int slot = findEmptySlot(arr, capacity, argkey);
        if (slot == -1)
        {
            printf("Hash table full!\n");
            free(br);
            free(newnode);
            return;
        }
        arr[slot] = br;
    }
}

void get(Block **arr, int capacity, int keyarg, qnode **head, qnode **tail)
{

    int idx = hashfun(arr, capacity, keyarg);

    // if not present
    if (idx == -1)
    {
        printf("NULL\n");
        return;
    }

    printf("%s\n", arr[idx]->node->value);

    // insert after head if not
    if ((*head)->next == arr[idx]->node)
        return; // already at head

    qnode *curr = arr[idx]->node;
    qnode *currprev = curr->prev;
    qnode *currnext = curr->next;

    curr->next = NULL;
    curr->prev = NULL;

    currprev->next = currnext;
    currnext->prev = currprev;

    curr->next = (*head)->next;
    curr->prev = (*head);

    (*head)->next->prev = curr;
    (*head)->next = curr;
}

int main()
{
    // 1 build a hashmap using open addressing with int , Node *
    // 2 build a dll with head and tail as -1 and insert  nodes bw them which will have key , value
    // 3 when put fun comes look if it present in map if not insert in map with key , Node * , but insert only when curr size is < capacity
    // 4 if not present insert in map and insert that node of dll after head at from as mru
    // 5 get fun first look if present in map , if yes get that node from back to front just after head

    Block **arr;
    int capacity;
    int currsize = 0;

    qnode *head = (qnode *)malloc(sizeof(qnode));
    qnode *tail = (qnode *)malloc(sizeof(qnode));

    head->key = -1;
    strcpy(head->value, "-1");
    head->next = tail;
    head->prev = NULL;

    tail->key = -1;
    strcpy(tail->value, "-1");
    tail->next = NULL;
    tail->prev = head;

    char command[50];
    int keyarg;
    char valarg[50];

    while (true)
    {
        scanf("%s", command);
        if (strcmp(command, "exit") == 0)
        {
            return 0;
        }
        else if (strcmp(command, "createCache") == 0)
        {

            scanf("%d", &capacity);
            arr = createCache(capacity);
        }
        else if (strcmp(command, "put") == 0)
        {
            scanf("%d", &keyarg);
            scanf("%s", valarg);

            put(arr, capacity, keyarg, valarg, &currsize, &head, &tail);
        }
        else if (strcmp(command, "get") == 0)
        {
            scanf("%d", &keyarg);

            get(arr, capacity, keyarg, &head, &tail);
        }
        else
            printf("Invalid Command !\n");
    }
}