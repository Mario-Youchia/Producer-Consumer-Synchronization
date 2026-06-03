#include "headers.h"

// Declaring and initializing variables that will be used by semaphores
// and shared memory (buffer)
struct buffer* shmaddr; // address of shared memory (buffer)
int shmid = 0; // id of shared memory (buffer)
int mutex = 0; // variable used to lock critical section
int empty = N; // number of empty slots in buffer
int full = 0; // number of non-empty slots in buffer
int bufferSize = N; // size of buffer determined by user

// This handler is executed when sending an interrupt signal to consumer process
void handler(int signum)
{
    (void)signum;
	// Cannot enter the following section until all processes accessing the shared buffer finish and leave it to prevent race conditions
    down(mutex);
	// If there are other processes that are attached to the shared buffer
	if (shmaddr->numberOfProcessesInCriticalRegion != 1)
	{
		// Since consumer process is interrupted, the number of processes should be decremented by 1
        shmaddr->numberOfProcessesInCriticalRegion--;
		// Detach consumer process from shared buffer without removing the shared buffer itself because there are other 
		// processes that still accessing it.
		shmdt(shmaddr);
		// Allow other processes to access the critical region, and unblock the producer process. If the producer was blocked
		// because the shared buffer has no empty spaces, it will not wait anymore and it will be interrupted.
        up(mutex);
        up(empty);
		printf("Unblocking other processes from accessing the shared buffer has been done successfully!\n");
		printf("Unblocking producer process blocked due to empty buffer successfully!\n");
		printf("Consumer process has been detached from shared buffer successfully!\n");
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
	// Indicating that consumer has been started successfully!
	printf("Consumer started!\n");
	// Executing the handler function when SIGINT is sent.
	signal(SIGINT, handler);
	float RateOfConsumption = 0.0; // Variable to store the rate of consumption	
    // The index of the buffer array in which the consumer is to consume the existing item
    // Variable to store the index of the segment in the buffer in which the consumer will consume an item
	int ConsumerIndex = 0;
	// If the buffer is empty and the consumer process is blocked until something get produced to the buffer, but the producer
	// interrupted or exited for any reason. This variable is used to handle this case.
    int EmptyBufferCase = 0;
	int consumerPID = getpid();

	if (argc < 2)
	{
		perror("Rate of consumption should be passed!");
		exit (-1);
	}
	else if (argc > 2)
	{
		perror("Exactly one rate argument is required!");
		exit (-1);
	}

	RateOfConsumption = atof(argv[1]);
	printf("The rate of consumption you have entered is: %0.2f\n", RateOfConsumption);
	
	// Creating or getting a shared buffer ID
    shmid = shmget(4321, sizeof(struct buffer), 0644 | IPC_CREAT);
    if(shmid == -1)
    {
		perror("Couldn't create shared buffer!\n");
        exit(-1);
    }
	printf("Shared buffer created successfully with ID = %d\n", shmid);
	
	// Attach the shared buffer to consumer process
	shmaddr = shmat(shmid, (void *)0, 0);
    if (shmaddr == (void *)-1)
    {
        perror("Error in attaching the shared buffer.\n");
        exit(-1);
    }
	printf("Shared buffer attached at address %p.\n", shmaddr);
	
	// Create and initialize semaphores: mutex semaphore to prevent race conditions by allowing only one process to access
	// the shared buffer at a time, and full semaphore to count the number of non-empty segments in the shared buffer.
	mutex = create_sem(1234, 0, 0);
    // Down mutex semaphore used to make sure that there is no process other than this process is accessing and modifying the critical region
    down(mutex);
    // Retrieve the number of segments of buffer from the shared buffer struct
    bufferSize = shmaddr->bufferSize;
    // Since this process has successfully entered the critical section, so the number of processes in the critical section should
    // be incremented by 1
    shmaddr->numberOfProcessesInCriticalRegion++;
    // Get the full semaphore created by producer process, it is used to count the non-empty segments in the shared buffer
    full = create_sem(2234, 0, 0);
    // Get the empty semaphore created by producer process, it is used to count the number of remaining empty segments in the shared buffer.
    empty = create_sem(1134, 0, 0);
    // Up mutex semaphore used to let another process to enter the critical region
    up(mutex);

    while(1) // Infinite loop
	{
        // Down mutex semaphore to enter the critical region (shared buffer)
        down(mutex);
		
		// Check if this is the only process attached to the memory and if the buffer is empty
		if (shmaddr->numberOfProcessesInCriticalRegion == 1 && shmaddr->numberOfItemsInBuffer == 0)
		{
			printf("Consumer process is the only process in critical region, and it cannot consume more items because buffer is empty.\n");
            // Up mutex semaphore indicating that there is no process in critical region, and to be able to terminate the process successfully.
            up(mutex);
			kill(consumerPID, SIGINT);
		}
		// Otherwise, if there are another process in the critical region or buffer is not empty
        // Up mutex semaphore to let another process enters the critical region
        up(mutex);
		// The following section consumes an item from buffer
        printf("Consuming item from buffer ....\n");
		// Down full semaphore used to make sure that there is something in buffer to consume, otherwise consumer process will be 
		// blocked until there is anything to consume from buffer.
		down(full);
		// Down mutex semaphore used to make sure that there is no process other than this process is accessing and modifying the critical region
        down(mutex);
		// Handling case: If consumer process get unblocked and the buffer is empty
        if ((!EmptyBufferCase) && (shmaddr->numberOfProcessesInCriticalRegion == 1))
		{
			// Setting FullBufferCase to 1 to indicate that the producer is interrupted and to break the if statement in the following loops 
			EmptyBufferCase = 1;
			// If the segments of buffer are all empty, i.e. the buffer is empty. Interrupt the consumer process but make sure
			// to up mutex semaphore in order to terminate the process successfully
            if (shmaddr->numberOfItemsInBuffer == 0)
			{
				up(mutex);
				kill(consumerPID, SIGINT);
            }
			// If there are non-empty segments in the buffer, down the full semaphore because producer process called the up function
			// when it was being terminated.
            else down(full);
        }
		// Decrease the number of items in the buffer by 1 to indicate that one segment has been consumed
        shmaddr->numberOfItemsInBuffer--;
		// Up mutex semaphore to let another process to enter the critical region, up empty semaphore to increase the count of 
		// empty segments in buffer by 1
        up(mutex);
        up(empty);
		// Printing the info of the last consumed item
		printf("Item %d has been consumed successfully!\n", shmaddr->buffer[ConsumerIndex % bufferSize]); //ConsumerIndex will exceed 
        // the maximum size of buffer due to production-consumption process but the remainder will not.
        // Increase the index of the consumer process to be used in the next consumption loop as an index in the buffer
        ConsumerIndex++;
		// Wait a time = 1/RateOfConsumption after each loop to control the rate of consumption. The unit of the rate of consumption
		// passed as an argument is #processes/sec, so the reciprocal is the time between each two processes. Multiply this reciprocal
		// by 10^6 because usleep function measures the time in microseconds unit.
        usleep(1000000/RateOfConsumption);
    }
    return 0;
}