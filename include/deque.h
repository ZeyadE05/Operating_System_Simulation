//
// Created by pc on 4/11/2026.
//

#ifndef OS_C_DEQUE_H
#define OS_C_DEQUE_H
#include "structs.h"

Deque *createDeque();
void pushTail(Deque *queue, int data);
int popHead(Deque *queue);
void printQueue(Deque *queue, const char *name);
void freeDeque(Deque *queue);
int isEmpty(Deque *dq);
int peekHead(Deque *queue);
#endif //OS_C_DEQUE_H
//submission 1
