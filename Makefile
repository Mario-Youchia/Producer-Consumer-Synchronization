CC = gcc
CFLAGS = -Wall -Wextra -std=gnu99

all: producer.out consumer.out

producer.out: producer.c headers.h
	$(CC) $(CFLAGS) -o producer.out producer.c

consumer.out: consumer.c headers.h
	$(CC) $(CFLAGS) -o consumer.out consumer.c

clean:
	rm -f producer.out consumer.out

clean-ipc:
	-ipcrm -M 0x000010e1
	-ipcrm -S 0x000004d2
	-ipcrm -S 0x0000046e
	-ipcrm -S 0x000008ba
