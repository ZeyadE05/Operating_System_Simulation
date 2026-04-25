#include <stdio.h>
#include <stdlib.h>
#include "../include/structs.h"


Deque *createDeque()
{
    Deque *dq = (Deque *)malloc(sizeof(Deque));
    if (!dq)
        return NULL;
    dq->head = dq->tail = NULL;
    dq->size = 0;
    return dq;
}

int isEmpty(Deque *dq)
{
    return (dq == NULL || dq->size == 0);
}

void pushTail(Deque *dq, int pid)
{
    Node *newNode = (Node *)malloc(sizeof(Node));
    newNode->processID = pid;
    newNode->next = NULL;
    newNode->prev = dq->tail;

    if (isEmpty(dq))
    {
        dq->head = dq->tail = newNode;
    }
    else
    {
        dq->tail->next = newNode;
        dq->tail = newNode;
    }
    dq->size++;
}

void pushHead(Deque *dq, int pid)
{
    Node *newNode = (Node *)malloc(sizeof(Node));
    newNode->processID = pid;
    newNode->prev = NULL;
    newNode->next = dq->head;

    if (isEmpty(dq))
    {
        dq->head = dq->tail = newNode;
    }
    else
    {
        dq->head->prev = newNode;
        dq->head = newNode;
    }
    dq->size++;
}

int popHead(Deque *dq)
{
    if (isEmpty(dq))
        return -1;

    Node *temp = dq->head;
    int pid = temp->processID;
    dq->head = dq->head->next;

    if (dq->head == NULL)
    {
        dq->tail = NULL;
    }
    else
    {
        dq->head->prev = NULL;
    }

    free(temp);
    dq->size--;
    return pid;
}

int popTail(Deque *dq)
{
    if (isEmpty(dq))
        return -1;

    Node *temp = dq->tail;
    int pid = temp->processID;
    dq->tail = dq->tail->prev;

    if (dq->tail == NULL)
    {
        dq->head = NULL;
    }
    else
    {
        dq->tail->next = NULL;
    }

    free(temp);
    dq->size--;
    return pid;
}

int peekHead(Deque *dq)
{
    if (isEmpty(dq))
        return -1;
    return dq->head->processID;
}

void printQueue(Deque *dq, char *queueName)
{
    printf("%s: [", queueName);
    Node *current = dq->head;
    while (current != NULL)
    {
        printf("%d", current->processID);
        if (current->next != NULL)
            printf(", ");
        current = current->next;
    }
    printf("]\n");
}

void freeDeque(Deque *dq)
{
    while (!isEmpty(dq))
    {
        popHead(dq);
    }
    free(dq);
}

// int main()
// {
//     Deque *readyQueue = createDeque();
//     pushTail(readyQueue, 1);
//     pushTail(readyQueue, 2);
//     pushTail(readyQueue, 4);
//     printQueue(readyQueue, "Ready Queue");
//
//     int pid = popHead(readyQueue);
//     printf("Scheduled Process ID: %d\n", pid);
//     printQueue(readyQueue, "Ready Queue after scheduling");
//
//     freeDeque(readyQueue);
//     return 0;
// }
//submission 1