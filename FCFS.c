#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

// maintain ready , waiting and term q
typedef struct Node
{
    int id;
    char name[50];
    int bt;
    int ioduration;
    int total_io;
    int iostart;
    int turnaround;
    int waiting;
    int currtime;
    bool iodone;
    bool terminated;

    struct Node *next;
} Node;

Node *readyfront = NULL;
Node *readyback = NULL;

Node *waitingfront = NULL;
Node *waitingback = NULL;

Node *termfront = NULL;
Node *termback = NULL;

typedef struct killNode
{
    int id;
    int killtime;

    struct killNode *next;
} killNode;

killNode *killhead = NULL;

typedef struct Block
{
    int key;
    Node *value;
} Block;

void put(Block **arr, int capacity, Node *newnode)
{
    // linear probing
    for (int step = 0; step < capacity; step++)
    {
        int idx = ((newnode->id % capacity) + step) % capacity;

        if (arr[idx] == NULL)
        {
            // insert enrtry
            Block *br = (Block *)malloc(sizeof(Block));
            br->key = newnode->id;
            br->value = newnode;

            arr[idx] = br;
            return;
        }
    }
}

Node *get(Block **arr, int capacity, int key)
{

    for (int step = 0; step < capacity; step++)
    {
        int idx = ((key % capacity) + step) % capacity;

        if (arr[idx] != NULL && arr[idx]->key == key)
        {
            return arr[idx]->value;
        }
    }

    return NULL;
}

void removeprocess(Block **arr, int capacity, int *tick)
{
    int key = killhead->id;

    // remove the node from kill ll
    killNode *t = killhead;
    killhead = killhead->next;

    t->next = NULL;
    free(t);

    Node *target = get(arr, capacity, key);

    if (target == NULL)
        return;

    target->terminated = true;
    target->turnaround = *tick;

    // search in ready , waiting q and move it in termq
    Node *temp = readyfront;
    Node *prev = NULL;

    while (temp != NULL)
    {
        if (temp == target)
        {
            // found
            if (prev == NULL)
            {
                readyfront = readyfront->next;
                if (readyfront == NULL)
                    readyback = NULL;
                temp->next = NULL;
            }
            else
            {
                prev->next = temp->next;
                temp->next = NULL;

                if (temp == readyback)
                    readyback = prev;
            }

            // push in termq
            if (termfront == NULL)
            {
                termfront = temp;
                termback = temp;
            }
            else
            {
                termback->next = temp;
                termback = temp;
            }

            return;
        }

        prev = temp;
        temp = temp->next;
    }

    // now search in waiting q
    temp = waitingfront;
    prev = NULL;

    while (temp != NULL)
    {
        if (temp == target)
        {
            // found
            if (prev == NULL)
            {
                waitingfront = waitingfront->next;
                if (waitingfront == NULL)
                    waitingback = NULL;
                temp->next = NULL;
            }
            else
            {
                prev->next = temp->next;
                temp->next = NULL;
                if (temp == waitingback)
                {
                    waitingback = prev;
                }
            }

            // push in termq
            if (termfront == NULL)
            {
                termfront = temp;
                termback = temp;
            }
            else
            {
                termback->next = temp;
                termback = temp;
            }

            return;
        }

        prev = temp;
        temp = temp->next;
    }
}

void tickUpdate(Node *running, int *tick, Block **arr, int capacity)
{
    // waiting queue ke har process ka I/O 1 tick ghatao
    Node *prev = NULL;
    Node *curr = waitingfront;

    while (curr != NULL)
    {

        curr->ioduration -= 1;

        if (curr->ioduration <= 0)
        {
            // curr node ko waiting se hatao and ready me push karo
            curr->ioduration = 0;

            Node *temp = curr;

            curr = curr->next;

            if (temp == waitingfront)
            {
                waitingfront = waitingfront->next;
                temp->next = NULL;
                if (waitingfront == NULL)
                    waitingback = NULL;
            }
            else
            {
                prev->next = curr;
                temp->next = NULL;
            }

            // insert in ready q
            if (readyfront == NULL)
            {
                readyfront = temp;
                readyback = temp;
            }
            else
            {
                readyback->next = temp;
                readyback = temp;
            }
        }
        else
        {
            curr->waiting += 1;
            prev = curr;
            curr = curr->next;
        }
    }

    // jo processes ready queue mein wait kar rahe hain (aur abhi run nahi ho rahe), unka waiting badhao
    Node *temp = readyfront;
    while (temp != NULL)
    {
        if (temp != running)
        {
            temp->waiting += 1;
        }
        temp = temp->next;
    }

    //  time tick aage badhao
    *tick += 1;

    // check if any time  gets kill of any process
    if (killhead != NULL && killhead->killtime == *tick)
    {
        removeprocess(arr, capacity, tick);
    }
}

void cpurunning(Node *newnode, int *tick, Block **arr, int capacity)
{
    // start inc tick until curr time of process is not equal to burst time
    while (newnode->currtime < newnode->bt && newnode->terminated == false)
    {

        // process I/O start (sirf ek baar)
        if (!newnode->iodone && newnode->iostart != 0 && newnode->currtime == newnode->iostart)
        {
            newnode->iodone = true;

            // make it to waiting q
            if (waitingfront == NULL)
            {
                waitingfront = newnode;
                waitingback = newnode;
            }
            else
            {
                waitingback->next = newnode;
                waitingback = newnode;
            }

            // remove from ready
            Node *temp = readyfront;
            readyfront = readyfront->next;
            temp->next = NULL;

            if (readyfront == NULL)
            {
                readyback = NULL;
            }
            return;
        }
        else
        {
            newnode->currtime += 1;
            tickUpdate(newnode, tick, arr, capacity);
        }
    }

    if (newnode->terminated == true)
        return;

    // process executed -> remove from ready q and add to terminated q
    Node *temp = readyfront;
    readyfront = readyfront->next;
    temp->next = NULL;

    if (readyfront == NULL)
    {
        readyback = NULL;
    }

    newnode->turnaround = *tick;
    newnode->next = NULL;

    if (termfront == NULL)
    {
        termfront = newnode;
        termback = newnode;
    }
    else
    {
        termback->next = newnode;
        termback = newnode;
    }
}

int main()
{
    int tick = 0;

    printf("Enter no of operations u wish to enter : ");
    int nums;
    scanf("%d", &nums);

    int capacity = nums;
    Block **arr = (Block **)malloc(nums * sizeof(Block *));
    for (int i = 0; i < nums; i++)
    {
        arr[i] = NULL;
    }

    for (int i = 0; i < nums; i++)
    {

        printf("Enter process name : ");
        char processtype[50];
        scanf("%s", processtype);

        if (strcmp(processtype, "KILL") == 0)
        {
            // insert in kill ll sorted

            killNode *newnode = (killNode *)malloc(sizeof(killNode));
            newnode->next = NULL;

            printf("Enter Process ID to kill : ");
            scanf("%d", &newnode->id);

            printf("Enter kill duration : ");
            scanf("%d", &newnode->killtime);

            if (killhead == NULL)
            {
                killhead = newnode;
            }
            else
            {

                // 1 4 ->0
                if (newnode->killtime < killhead->killtime)
                {
                    newnode->next = killhead;
                    killhead = newnode;
                }
                else
                {
                    killNode *curr = killhead;
                    while (curr != NULL && curr->next != NULL)
                    {
                        if (curr->next->killtime < newnode->killtime)
                        {
                            curr = curr->next;
                        }
                        else
                            break;
                    }
                    // insert after curr
                    if (curr->next != NULL)
                    {
                        newnode->next = curr->next;
                        curr->next = newnode;
                    }
                    else
                    {
                        curr->next = newnode;
                    }
                }
                // 1 4 -> 3
            }

            continue;
        }

        Node *newnode = (Node *)malloc(sizeof(Node));

        strcpy(newnode->name, processtype);

        printf("Enter process ID : ");
        scanf("%d", &newnode->id);

        printf("Enter CPU Burst Time : ");
        scanf("%d", &newnode->bt);

        printf("Enter I/O Start Time : ");
        scanf("%d", &newnode->iostart);

        printf("Enter I/O Duration Time : ");
        scanf("%d", &newnode->ioduration);

        newnode->total_io = newnode->ioduration;
        newnode->turnaround = 0;
        newnode->waiting = 0;
        newnode->currtime = 0;
        newnode->iodone = false;
        newnode->terminated = false;
        newnode->next = NULL;

        // insert in ready q
        if (readyfront == NULL)
        {
            readyfront = newnode;
            readyback = newnode;
        }
        else
        {
            readyback->next = newnode;
            readyback = newnode;
        }

        // insert enry in map
        put(arr, nums, newnode);
    }

    // run until both ready and waiting queues are empty
    while (readyfront != NULL || waitingfront != NULL)
    {
        if (readyfront != NULL)
        {
            cpurunning(readyfront, &tick, arr, capacity);
        }
        else
        {
            tickUpdate(NULL, &tick, arr, capacity);
        }
    }

    printf("\nPID\tName\tCPU\tIO\tTurnaround\tWaiting\n");
    Node *t = termfront;
    while (t != NULL)
    {
        printf("%d\t%s\t%d\t%d\t%d\t\t%d\n",
               t->id, t->name, t->bt, t->total_io, t->turnaround, t->waiting);
        t = t->next;
    }

    // free allocated nodes
    while (termfront != NULL)
    {
        Node *temp = termfront;
        termfront = termfront->next;
        temp->next = NULL;
        free(temp);
    }

    return 0;
}