#include "headers.h"

// Declaring and initializing variables that will be used by semaphores
// and shared memory (buffer)
struct buffer* shmaddr; // address of shared memory (buffer)
int shmid = 0; // id of shared memory (buffer)
int mutex = 0; // variable used to lock critical section
int empty = N; // number of empty slots in buffer
int full = 0; // number of non-empty slots in buffer
int bufferSize = N; // size of buffer determined by user

// This handler is executed when sending an interrupt signal to producer process
void handler(int signum)
{
    (void)signum;
	// Cannot enter the following section until all processes accessing the shared buffer finish and leave it to prevent race conditions
    down(mutex);
	// If there are other processes that are attached to the shared buffer
	if (shmaddr->numberOfProcessesInCriticalRegion != 1)
	{
		// Since producer process is interrupted, the number of processes should be decremented by 1
        shmaddr->numberOfProcessesInCriticalRegion--;
		// Detach producer process from shared buffer without removing the shared buffer itself because there are other 
		// processes that still accessing it.
		shmdt(shmaddr);
		// Allow other processes to access the critical region, and unblock the consumer process. If the consumer was blocked
		// because the shared buffer has no items to consume, it will not wait anymore and it will be interrupted.
        up(mutex);
        up(full);
		printf("Unblocking other processes from accessing the shared buffer has been done successfully!\n");
		printf("Unblocking consumer process blocked due to empty buffer successfully!\n");
		printf("Producer process has been detached from shared buffer successfully!\n");
	}
	// If producer process is the only process attached to shared buffer,
	// destroy semaphores and remove the shared buffer
    else
	{	
		// Remove the shared buffer, this segment of memory will not be shared anymore between producer and consumer
		shmctl(shmid, IPC_RMID, (struct shmid_ds*)0);
		// Destroy the semaphores
        destroy_sem(mutex);
        destroy_sem(empty);
        destroy_sem(full);
		printf("Semaphores and shared buffer have been destroyed successfully!\n");
    }
    exit(-1);
}

int main(int argc, char * argv[])
{
	// Indicating that producer has been started successfully!
	printf("Producer started!\n");
	// Executing the handler function when SIGINT is sent.
	signal(SIGINT, handler);
	float RateOfProduction = 0.0; // Variable to store the rate of production
	int tempSize = 0; // Variable to store the size of the buffer entered by the user until making sure that the size is valid
	// The index of the buffer array in which the producer is to add its produced item
    // Variable to store the index of the segment in the buffer in which the producer will add an item to be producer
	int ProducerIndex = 0;
	// If the buffer is full and the producer process is blocked until something get consumed from the buffer, but the consumer
	// interrupted or exited for any reason. This variable is used to handle this case.
    int FullBufferCase = 0;
	int producerPID = getpid();

	if (argc < 2)
	{
		perror("Rate of production should be passed!");
		exit (-1);
	}
	else if (argc > 2)
	{
		perror("Exactly one rate argument is required!");
		exit (-1);
	}

	RateOfProduction = atof(argv[1]);
	printf("The rate of production you have entered is: %0.2f\n", RateOfProduction);
	
	// Creating or getting a shared buffer ID
    shmid = shmget(4321, sizeof(struct buffer), 0644 | IPC_CREAT);
    if(shmid == -1)
    {
		perror("Couldn't create shared buffer!\n");
        exit(-1);
    }
	printf("Shared buffer created successfully with ID = %d\n", shmid);
	
	// Attach the shared buffer to producer process
	shmaddr = shmat(shmid, (void *)0, 0);
    if (shmaddr == (void *)-1)
    {
        perror("Error in attaching the shared buffer.\n");
        exit(-1);
    }
	printf("Shared buffer attached at address %p.\n", shmaddr);
	
	// Create and initialize semaphores: mutex semaphore to prevent race conditions by allowing only one process to access
	// the shared buffer at a time, and full semaphore to count the number of non-empty segments in the shared buffer.
	mutex = create_sem(1234, 0, 1);
    full = create_sem(2234, 0, 1);
	
	// Asking the user to determine the size of the shared buffer, this buffer consists of maximum 100 segments, and minimum 1 segment
    printf("Enter number of segments in the shared buffer [1-100]:\n");
    scanf("%d", &tempSize);
	// If user input is not valid, i.e. number of segments is greater than 100 or less than 1. Then, asking the user to re-enter the number of segments.
    while (tempSize > 100 || tempSize < 1) 
	{
		printf("Invalid number of segments! Try again.\n");
        printf("Enter number of segments in the shared buffer [1-100]:\n");
        scanf("%d", &tempSize);
    }
	bufferSize = tempSize;
	// Create and initialize empty semaphore used to count the number of remaining empty segments in the shared buffer.
	empty = create_sem(1134, bufferSize, 1);
	shmaddr->bufferSize = bufferSize;

	// Setting the number of processes that can enter the critical region to 1
    shmaddr->numberOfProcessesInCriticalRegion = 1;
	// Be able to enter the critical region
	up(mutex);
	while(1) // Infinite loop
	{
        // Down mutex semaphore to enter the critical region (shared buffer)
        down(mutex);
		
		// Check if this is the only process attached to the memory and if the buffer is full
		if (shmaddr->numberOfProcessesInCriticalRegion == 1 && shmaddr->numberOfItemsInBuffer == bufferSize)
		{
			printf("Producer process is the only process in critical region, and it cannot produce more items because buffer is full.\n");
            // Up mutex semaphore indicating that there is no process in critical region, and to be able to terminate the process successfully.
            up(mutex);
			kill(producerPID, SIGINT);
		}
		// Otherwise, if there are another process in the critical region or buffer is not full
        // Up mutex semaphore to let another process enters the critical region
        up(mutex);
		// The following section creates an item in buffer
        printf("Producing item to put in buffer ....\n");
		// Down empty semaphore used to make sure that there is an empty space in the buffer, otherwise producer process will be 
		// blocked until there is an empty space in buffer.
		down(empty);
		// Down mutex semaphore used to make sure that there is no process other than this process is accessing and modifying the critical region
        down(mutex);
		// Handling case: If producer process get unblocked and there is no empty space in the buffer
        if ((!FullBufferCase) && (shmaddr->numberOfProcessesInCriticalRegion == 1))
		{
			// Setting FullBufferCase to 1 to indicate that the consumer is interrupted and to break the if statement in the following loops 
			FullBufferCase = 1;
			// If the segments of buffer are all occupied, i.e. the buffer is full. Interrupt the producer process but make sure
			// to up mutex semaphore in order to terminate the process successfully
            if (shmaddr->numberOfItemsInBuffer == bufferSize)
			{
				up(mutex);
				kill(producerPID, SIGINT);
            }
			// If there are empty segments in the buffer, down the empty semaphore because consumer process called the up function
			// when it was being terminated.
            else down(empty);
        }
		
		// Store the item (number of items in the buffer) in one segment in the buffer, the index is remainder of ProducerIndex
		// and bufferSize to ensure that the index will not exceed the size indicated by the user or the maximum size of the buffer.
		// Then, increase the number of items in the buffer by 1 to indicate that one segment has been occupied
        shmaddr->buffer[ProducerIndex % bufferSize] = shmaddr->numberOfItemsInBuffer; //ProducerIndex will exceed the maximum size
		// of buffer due to production-consumption process but the remainder will not.
        shmaddr->numberOfItemsInBuffer++;
		// Up mutex semaphore to let another process to enter the critical region, up full semaphore to increase the count of 
		// non-empty segments in buffer by 1
        up(mutex);
        up(full);
		// Printing the info of the last produced item
		printf("Item %d has been produced successfully!\n", shmaddr->numberOfItemsInBuffer);
        // Increase the index of the producer process to be used in the next production loop as an index in the buffer
        ProducerIndex++;
		// Wait a time = 1/RateOfProduction after each loop to control the rate of production. The unit of the rate of production
		// passed as an argument is #processes/sec, so the reciprocal is the time between each two processes. Multiply this reciprocal
		// by 10^6 because usleep function measures the time in microseconds unit.
        usleep(1000000/RateOfProduction);
    }
	return 0; // Terminate the main function, will not be executed because the while loop is infinite.
}