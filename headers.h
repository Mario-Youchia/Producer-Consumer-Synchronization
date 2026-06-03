#pragma once
#ifndef HEADER_H
#define HEADER_H
#define N 100
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <signal.h>
//#include <sys/msg.h>
//#include <string.h>
//#include <ctype.h>
//#include <time.h>


// buffer struct to store information about the shared buffer among producer and consumer processes
typedef struct buffer 
{
    int bufferSize; // Size of the buffer from user, should be <= N
    int buffer[N]; // Shared buffer of maximum size N
    int numberOfItemsInBuffer; // Existing items in buffer
    int numberOfProcessesInCriticalRegion; // Number of processes accessing the critical region
} buffer;


/* arg for semctl system calls. */
union Semun
{
    int val;                /* value for SETVAL */
    struct semid_ds* buf;   /* buffer for IPC_STAT & IPC_SET */
    unsigned short* array;          /* array for GETALL & SETALL */
    struct seminfo* __buf;  /* buffer for IPC_INFO */
    void* __pad;
};

int create_sem(int key, int initial_value, bool isBinary)
{
    union Semun semun;

    int sem = semget(key, 1, 0666 | IPC_CREAT);

    if (sem == -1)
    {
        perror("Error in create sem");
        exit(-1);
    }
    if (isBinary)
    {
        semun.val = initial_value;  /* initial value of the semaphore, Binary semaphore */
        if (semctl(sem, 0, SETVAL, semun) == -1)
        {  
            perror("Error in semctl");
            exit(-1);
        }
    }

    return sem;
}

void destroy_sem(int sem)
{
    if (semctl(sem, 0, IPC_RMID) == -1)
    {
        perror("Error in semctl");
        exit(-1);
    }
}

void down(int sem)
{
    struct sembuf p_op;

    p_op.sem_num = 0;
    p_op.sem_op = -1;
    p_op.sem_flg = !IPC_NOWAIT;

    if (semop(sem, &p_op, 1) == -1)
    {
        perror("Error in down()");
        exit(-1);
    }
}

void up(int sem)
{
    struct sembuf v_op;

    v_op.sem_num = 0;
    v_op.sem_op = 1;
    v_op.sem_flg = !IPC_NOWAIT;

    if (semop(sem, &v_op, 1) == -1)
    {
        perror("Error in up()");
        exit(-1);
    }
}
#endif